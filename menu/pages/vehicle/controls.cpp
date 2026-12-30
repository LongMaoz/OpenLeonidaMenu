#include "vehicle/devices.hpp"
#include "vehicle/rainbow_neon.hpp"
#include "vehicle/vehicle.hpp"

using namespace ol;

namespace {

bool doorsOpen;
int32_t door; /* 0 for all, or its number */
int32_t doorAction;
bool locked;
int32_t windowAction;
int32_t lights; /* index into lightNames */
int32_t indicators;
bool engineOn;
bool alarm;
bool siren;
bool sirenMuted;

/* --- Doors and windows ----------------------------------------------------------------------- */

constexpr const char *doorActions[] = {"打开", "关闭", "打掉", nullptr};
constexpr const char *windowActions[] = {"降下", "升起", "粉碎", "移除玻璃", nullptr};

void changeDoors() {
    const Vehicle vehicle = Player::current().lastVehicle();
    if (doorsOpen) {
        devices::openDoors(vehicle);
    } else {
        devices::shutDoors(vehicle);
    }
}

void useDoor() {
    constexpr NativeId natives[] = {
        menu::natives::vehicleOpenDoor,
        menu::natives::vehicleShutDoor,
        menu::natives::vehicleBreakDoor,
    };
    const Vehicle vehicle = Player::current().lastVehicle();
    for (int32_t i = 0; i < devices::doors; i++) {
        if (door == 0 || door == i + 1) {
            natives[doorAction].call(vehicle, i, 0, 0);
        }
    }
}

void useWindows() {
    constexpr void (*actions[])(const Vehicle &vehicle) = {
        devices::lowerWindows,
        devices::raiseWindows,
        devices::smashWindows,
        devices::removeWindows,
    };
    actions[windowAction](Player::current().lastVehicle());
}

/* --- Lights ---------------------------------------------------------------------------------- */

constexpr const char *lightNames[] = {"自动", "关闭", "开启", "远光灯", nullptr};
constexpr int32_t lightsOn = 2;
constexpr int32_t fullBeam = 3;

namespace indicator {

constexpr int32_t hazards = 1;
constexpr int32_t left = 2;
constexpr const char *names[] = {"关闭", "双闪", "左", "右", nullptr};

} // namespace indicator

bool isOtherSide;

/* Only one side can be on, so the hazard lights take turns. */
void applyIndicators(const Entity &vehicle, bool on) {
    constexpr int32_t rightSide = 0;
    constexpr int32_t leftSide = 1;
    const bool isLeft = indicators == indicator::left || (indicators == indicator::hazards && isOtherSide);
    menu::natives::vehicleIndicator.call(vehicle, isLeft ? rightSide : leftSide, false, 0);
    menu::natives::vehicleIndicator.call(vehicle, isLeft ? leftSide : rightSide, on, 0);
}

/* --- Neon ------------------------------------------------------------------------------------ */

int32_t neon; /* in neonNames */

/* --- What stays on --------------------------------------------------------------------------- */

void applyEngine(const Entity &entity, bool on) {
    const Vehicle vehicle = entity.asVehicle();
    if (on) {
        vehicle.startEngine();
    } else {
        vehicle.letEngineStop();
    }
}

bool areIndicatorsSet;

void setLights(const Vehicle &vehicle, int32_t choice) {
    menu::natives::vehicleSetLights.call(vehicle, choice == fullBeam ? lightsOn : choice);
    menu::natives::vehicleSetFullBeam.call(vehicle, choice == fullBeam);
}

/* Only once for a choice and a vehicle, so that the player can still use the light switch of the game. */
void updateLights(const Vehicle &vehicle) {
    static Vehicle lit;
    static int32_t set;
    if (vehicle != lit) {
        if (lit && set != 0) {
            setLights(lit, 0);
        }
        lit = vehicle;
        set = 0;
    }
    if (vehicle && set != lights) {
        setLights(vehicle, lights);
        set = lights;
    }
}

EntitySwitch switches[] = {
    {locked, [](const Entity &vehicle, bool on) { devices::lock(vehicle.asVehicle(), on); }},
    {engineOn, applyEngine},
    {alarm, [](const Entity &vehicle, bool on) { devices::setAlarm(vehicle.asVehicle(), on); }},
    {siren, [](const Entity &vehicle, bool on) { menu::natives::vehicleSiren.call(vehicle, on); }},
    {sirenMuted, [](const Entity &vehicle, bool on) { menu::natives::vehicleMuteSiren.call(vehicle, on); }},
    {areIndicatorsSet, applyIndicators},
};

void frame() {
    constexpr uint32_t hazardFrames = 20;
    const Vehicle vehicle = Player::current().lastVehicle();
    areIndicatorsSet = indicators != 0;
    for (EntitySwitch &each : switches) {
        each.update(vehicle);
    }
    updateLights(vehicle);
    if (indicators == indicator::hazards && frameNumber() % hazardFrames == 0 && vehicle) {
        isOtherSide = !isOtherSide;
        applyIndicators(vehicle, true);
    }
    rainbowNeon::update(vehicle);
}

void writeDoor(TextWriter &out) {
    if (door == 0) {
        out.append("All doors");
    } else {
        out.append("Door ", door);
    }
}

constexpr IntRange doorRange = {.min = 0, .max = devices::doors, .step = 1, .initial = 0};

constexpr const OffsetId *doorNeeds =
    needs<menu::natives::vehicleOpenDoor, menu::natives::vehicleShutDoor, menu::natives::vehicleBreakDoor>;

constexpr Item neonItems[] = {
    Choice("霓虹底盘灯", neon, devices::neonNames)
        .color(devices::neonColorOf)
        .onChange([] { devices::setNeon(Player::current().lastVehicle(), neon); })
        .needs(needs<Vehicle::partNeeds>)
        .about("载具的一部分：它会一直保留，直到您选择“关闭”"),
    Choice("彩虹霓虹", rainbowNeon::speed, rainbowNeon::speedNames)
        .needs(needs<menu::natives::light>)
        .about("车下的灯会变色；它不需要霓虹灯"),
};

constexpr Item doorAndLightItems[] = {
    Toggle("打开车门", doorsOpen)
        .onChange(changeDoors)
        .needs(doorNeeds)
        .about("打开所有门；关闭它会关闭它们"),
    Number("哪扇门", door, doorRange).shows(writeDoor).needs(doorNeeds).about("下面的行适用于这一行"),
    Choice("车门", doorAction, doorActions)
        .onConfirm(useDoor)
        .needs(doorNeeds)
        .about("×键用上面选择的门来做到这一点"),
    Toggle("锁车门", locked).needs(needs<menu::natives::vehicleLock>).about("任何人都无法从外面进入"),
    Choice("所有车窗", windowAction, windowActions)
        .onConfirm(useWindows)
        .needs(needs<menu::natives::vehicleLowerWindows, menu::natives::vehicleRaiseWindow>)
        .about("Cross 对所有窗口执行此操作"),
    Choice("车灯", lights, lightNames)
        .needs(needs<menu::natives::vehicleSetLights, menu::natives::vehicleSetFullBeam>)
        .about("您仍然可以使用游戏自己的控件来更改它们"),
    Choice("转向灯", indicators, indicator::names)
        .needs(needs<menu::natives::vehicleIndicator>)
        .about("两侧危险闪烁"),
    Toggle("保持引擎运转", engineOn)
        .needs(needs<natives::vehicleKeepEngine>)
        .about("当你下车时发动机继续运转"),
    Toggle("警报", alarm)
        .needs(needs<menu::natives::vehicleStartAlarm, menu::natives::vehicleSetAlarm>)
        .about("熄灭直至您将其关闭"),
    Toggle("警笛", siren).needs(needs<menu::natives::vehicleSiren>).about("对于具有一个"),
    Toggle("静音警笛", sirenMuted)
        .needs(needs<menu::natives::vehicleMuteSiren>)
        .about("灯一直亮着没有声音"),
};

} // namespace

void showNeon(const Page & /*page*/) {
    neon = devices::neonOf(Player::current().lastVehicle());
}

const Feature controlsFeature = {.frame = frame};

const Rows neonRows = neonItems;
const Rows doorAndLightRows = doorAndLightItems;
