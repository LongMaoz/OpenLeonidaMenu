#include "vehicle/car_weapons.hpp"

#include "common/lowest_is.hpp"
#include "vehicle/carry.hpp"
#include "vehicle/crowd.hpp"
#include "vehicle/devices.hpp"
#include "vehicle/gadgets.hpp"
#include "vehicle/handling.hpp"
#include "vehicle/stunts.hpp"
#include "vehicle/tyre_smoke.hpp"
#include "vehicle/vehicle.hpp"

using namespace ol;

namespace {

bool frozen;
bool burning;
int32_t transparency;

void applyFreeze(const Entity &vehicle, bool on) {
    vehicle.setFrozen(on);
}

/* Holds a vehicle where it is. With a driver in it, the game's own freeze does nothing. */
class Standstill {
  public:
    void update(const Entity &vehicle) {
        constexpr float drift = 0.02F; /* metres that nobody sees */
        constexpr float jump = 1.0F;   /* a teleport, and not the engine */
        if (!frozen || !vehicle) {
            vehicle_ = {};
            return;
        }
        const float moved = vehicle.distanceTo(place_);
        if (vehicle != vehicle_ || moved > jump) {
            vehicle_ = vehicle;
            place_ = vehicle.position();
        } else if (moved > drift) {
            vehicle.setPosition(place_);
        }
        vehicle.setVelocity({});
        vehicle.setSpin(0.0F, 0.0F, 0.0F);
    }

  private:
    Entity vehicle_;
    Vec3 place_;
};

Standstill standstill;

void applyFire(const Entity &vehicle, bool on) {
    if (!on) {
        menu::natives::entityStopBurning.call(vehicle, 0.0F, 0, 0);
    } else if (!menu::natives::entityBurning.call<bool>(vehicle)) {
        menu::natives::entityBurn.call(vehicle, 1.0F, 0, 0);
    }
}

/* The game moves a passenger to the wheel after a while. The player stays until they get out or take the wheel. */
class SeatHold {
  public:
    /* The player may still be held from when the menu was loaded before. */
    static void reset() { isOn_ = true; }

    static void set(const Player &player, int32_t seat) {
        isOn_ = seat != seats::driver;
        player.setStaysInSeat(isOn_);
    }

    /* Else they would also stay a passenger of the next car that they get in on that side. */
    static void update(const Player &player) {
        if (isOn_ && natives::pedSetFlag.isKnown() && !player.vehicle()) {
            isOn_ = false;
            player.setStaysInSeat(false);
        }
    }

  private:
    static inline bool isOn_ = false;
};

constexpr const char *transparencyNames[] = {"关闭", "25%", "50%", "75%", "隐身", nullptr};

void applyTransparency(const Entity &vehicle, bool on) {
    constexpr int32_t opacities[] = {255, 90, 75, 40, 0}; /* vehicles stay solid above 100 */
    static_assert(count(transparencyNames) == count(opacities) + 1, "one name for each opacity");
    if (on) {
        menu::natives::entitySetAlpha.call(vehicle, opacities[transparency], 0);
    } else {
        menu::natives::entityResetAlpha.call(vehicle);
    }
}

bool isSeeThrough;

EntitySwitch switches[] = {
    {frozen, applyFreeze},
    {burning, applyFire},
    {isSeeThrough, applyTransparency},
};

void frame() {
    const Vehicle vehicle = Player::current().lastVehicle();
    SeatHold::update(Player::current());
    stunts::update();
    gadgets::update();
    carWeapons::update();
    carry::update();
    isSeeThrough = transparency != 0;
    standstill.update(vehicle);
    for (EntitySwitch &each : switches) {
        each.update(vehicle);
    }
}

void changeTransparency() {
    if (transparency != 0) {
        applyTransparency(Player::current().lastVehicle(), true);
    }
}

/* Counted from the driver, who has 0. The vehicle is empty when the player is in none. */
struct Seating {
    Player player = Player::current();
    Vehicle vehicle = player.vehicle();
    int32_t count = vehicle.seatCount();
    int32_t current = menu::natives::pedSeat.call<int32_t>(player) - seats::driver;

    [[nodiscard]] bool isFree(int32_t seat) const { return seat < count && vehicle.isSeatFree(seat + seats::driver); }

    void take(int32_t seat) const {
        SeatHold::set(player, seat + seats::driver);
        player.enter(vehicle, seat + seats::driver);
    }
};

/* Says so when the player is in no vehicle, or when it has no free seat to move to. */
template <bool (*move)(const Seating &seating)> void changeSeat() {
    const Seating seating;
    if (!seating.vehicle) {
        showProblem("Get in a vehicle first.");
    } else if (!move(seating)) {
        showProblem("There is no free seat.");
    }
}

bool takeNextSeat(const Seating &seating) {
    for (int32_t i = 1; i < seating.count; i++) {
        const int32_t seat = (seating.current + i) % seating.count;
        if (seating.isFree(seat)) {
            seating.take(seat);
            return true;
        }
    }
    return false;
}

/* The seats lie in pairs, side by side. */
bool climbOver(const Seating &seating) {
    const int32_t beside = seating.current % 2 == 0 ? seating.current + 1 : seating.current - 1;
    if (!seating.isFree(beside)) {
        return false;
    }
    SeatHold::set(seating.player, beside + seats::driver);
    menu::natives::pedShiftSeat.call(seating.player, seating.vehicle, beside + seats::driver);
    return true;
}

bool sitInTheBack(const Seating &seating) {
    constexpr int32_t firstBehind = 2;
    if (seating.current >= firstBehind) {
        return true;
    }
    for (int32_t seat = firstBehind; seat < seating.count; seat++) {
        if (seating.isFree(seat)) {
            seating.take(seat);
            return true;
        }
    }
    return false;
}

void bringVehicle() {
    constexpr float distance = 5.0F; /* metres */
    constexpr Vec3 above = {.z = 1.0F};
    const Player player = Player::current();
    const Vehicle vehicle = player.lastVehicle();
    if (!vehicle || player.vehicle()) {
        showProblem("Get out of a vehicle first.");
        return;
    }
    vehicle.setPosition(alongGround(player.position(), player.forward().horizontal() * distance) + above);
    vehicle.putOnGround();
}

void clone() {
    if (const Vehicle vehicle = Player::current().lastVehicle()) {
        spawnVehicle(static_cast<VehicleModel>(vehicle.model()));
    } else {
        showProblem("You have not used a vehicle yet.");
    }
}

void killEngine() {
    natives::vehicleSetEngineHealth.call(Player::current().lastVehicle(), 0.0F);
}

constexpr const OffsetId *moveNeeds = needs<stuntNeeds>;
constexpr auto seatNeeds = listOf<menu::natives::pedSeat, Vehicle::seatNeeds>;

constexpr Item lastCarItems[] = {
    Action("带来我上次的载具", bringVehicle)
        .foundBy("car come")
        .needs(needs<natives::entityMove, natives::vehicleOnGround, addresses::entityObject>)
        .about("将您最后使用的载具放在您面前；只能步行"),
    Action("复制我上次的载具", clone)
        .foundBy("clone car")
        .needs(needs<vehicleNeeds>)
        .about("同一型号的新的，没有油漆和零件"),
};

constexpr Item carLookItems[] = {
    Choice("轮胎烟雾颜色", tyreSmoke::color, tyreSmoke::colorNames)
        .color(tyreSmoke::sampleOf)
        .needs(needs<tyreSmoke::needed>)
        .about("轮胎打滑或打滑时冒烟"),
    Choice("透视", transparency, transparencyNames)
        .withoutPosition()
        .onChange(changeTransparency)
        .needs(needs<menu::natives::entitySetAlpha, menu::natives::entityResetAlpha>)
        .about("仅外观：它仍然击中物体"),
};

constexpr Item driftItems[] = {
    Toggle("漂移模式", driftMode)
        .needs(needs<handlingNeeds, menu::addresses::handlingWheels>)
        .about("您的载具在弯道中轻松滑动；代替下面的 Grip"),
    Toggle("立即停车", stunts::instantStop)
        .needs(moveNeeds)
        .about("将L2和Cross放在一起即可立即静止"),
};

constexpr Item stuntItems[] = {
    Choice("特技", stunts::trick, stunts::trickNames)
        .onConfirm(stunts::runTrick)
        .needs(moveNeeds)
        .about("×键用你乘坐的载具来做这件事；弹弓把它拉回来，然后向前射"),
    Choice("两轮驾驶", stunts::balance, stunts::balanceNames)
        .foundBy("stunt")
        .needs(moveNeeds)
        .about("只要按住 R1，载具就会保持两轮行驶"),
    Toggle("液压悬挂", gadgets::hydraulics)
        .needs(moveNeeds)
        .about("按L1跳跃；左摇杆使载具倾斜"),
    Toggle("旋转", stunts::spin).needs(moveNeeds).about("你的车一直在掉头"),
};

constexpr Item seatItems[] = {
    Action("下一个座位", changeSeat<takeNextSeat>)
        .needs(needs<seatNeeds, Person::enterNeeds>)
        .about("下一张是免费的"),
    Action("爬到旁边的座位", changeSeat<climbOver>)
        .needs(needs<seatNeeds, menu::natives::pedShiftSeat, natives::pedSetFlag>)
        .about("只有当没人坐在那里的时候"),
    Action("坐在后排", changeSeat<sitInTheBack>)
        .needs(needs<seatNeeds, Person::enterNeeds>)
        .about("前排后面的第一个空闲座位"),
};

constexpr Item drivingHelpItems[] = {
    Toggle("载我到导航点", gadgets::autoDrive)
        .foundBy("auto autopilot car")
        .onChange(gadgets::changeAutoDrive)
        .needs(
            needs<menu::natives::pedDriveTo, natives::pedStopTasks, menu::natives::pedSeat, menu::addresses::waypoint>)
        .about("坐在方向盘上：游戏为您驾驶并在您到达时停止"),
    Number("限速器", stunts::speedLimit, stunts::speedLimits, " km/h")
        .shows(lowestIs<"Off">)
        .needs(moveNeeds)
        .about("您的载具永远不会比这更快"),
};

constexpr Item carWeaponItems[] = {
    Choice("车载武器", carWeapons::weapon, carWeapons::weaponNames)
        .foundBy("car")
        .needs(needs<carWeapons::needed>)
        .about("开车时按住R3开火；炸弹高度需要20 m"),
    Toggle("碰撞炸弹", crowd::collisionBomb)
        .needs(needs<crowdNeeds, natives::pedExplosion>)
        .about("严重碰撞会在您的载具前方发生爆炸"),
};

constexpr Item troubleItems[] = {
    Toggle("冻结载具", frozen)
        .foundBy("car")
        .needs(needs<natives::entityFreeze, natives::entityMove, natives::entitySpin, Entity::velocityNeeds>)
        .about("在您关闭此功能之前，您的载具不会移动"),
    Toggle("载具着火", burning)
        .foundBy("car burn")
        .needs(needs<menu::natives::entityBurn, menu::natives::entityStopBurning>)
        .about("将其关闭即可将火扑灭"),
};

constexpr Item breakVehicleItems[] = {
    Action("损坏引擎", killEngine)
        .foundBy("kill")
        .needs(needs<natives::vehicleSetEngineHealth>)
        .about("它会停止，直到您修理载具为止"),
    Action("清空油箱", [] { Player::current().lastVehicle().setFuel(0.0F); })
        .foundBy("fuel gas")
        .needs(needs<natives::vehicleSetFuel>)
        .about("不留下任何燃料或费用"),
    Action("爆胎", [] { devices::burstTyres(Player::current().lastVehicle()); })
        .needs(needs<menu::natives::vehicleBreak>)
        .about("全部同时"),
    Action("损坏车身", [] { devices::wreckBody(Player::current().lastVehicle()); })
        .foundBy("destroy")
        .needs(needs<menu::natives::vehicleBreak>)
        .about("它仍然可以行驶，但看起来像是经历了一次严重的碰撞之后"),
    Action("爆炸", [] { Player::current().lastVehicle().explode(); })
        .needs(needs<natives::vehicleExplode>)
        .about("您上次使用的载具，以及您坐在车内时的载具"),
};

constexpr Item carryItems[] = {
    Choice("抬起最近载具", carry::mode, carry::modeNames)
        .needs(needs<carry::needed>)
        .about("25 m 内最近的载具会跟随您，直到您选择关闭"),
};

void init() {
    SeatHold::reset();
    carry::reset();
}

} // namespace

const Feature extrasFeature = {.init = init, .frame = frame};

const Rows lastCarRows = lastCarItems;
const Rows carLookRows = carLookItems;
const Rows driftRows = driftItems;
const Rows stuntRows = stuntItems;
const Rows seatRows = seatItems;
const Rows drivingHelpRows = drivingHelpItems;
const Rows carWeaponRows = carWeaponItems;
const Rows troubleRows = troubleItems;
const Rows breakVehicleRows = breakVehicleItems;
const Rows carryRows = carryItems;
