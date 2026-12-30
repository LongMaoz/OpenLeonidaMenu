#include "common/bring_vehicle.hpp"
#include "misc/nearby_pages.hpp"
#include "misc/nearby_pick.hpp"
#include "vehicle/devices.hpp"
#include "vehicle/stunts.hpp"
#include "vehicle/tuning.hpp"
#include "vehicle/vehicle.hpp"

using namespace ol;

namespace {

constinit NearbyPick pick(EntityKind::Vehicle);

/* Makes a function for vehicles work on entities. */
template <void (*act)(const Vehicle &vehicle)> void withVehicle(const Entity &entity) {
    act(entity.asVehicle());
}

template <void (*apply)(const Vehicle &vehicle, bool on)> void withVehicle(const Entity &entity, bool on) {
    apply(entity.asVehicle(), on);
}

/* --- Destroy and repair ---------------------------------------------------------------------- */

void explode(const Vehicle &vehicle) {
    vehicle.explode();
}

void killEngine(const Vehicle &vehicle) {
    natives::vehicleSetEngineHealth.call(vehicle, 0.0F);
}

void emptyFuel(const Vehicle &vehicle) {
    vehicle.setFuel(0.0F);
}

void refuel(const Vehicle &vehicle) {
    vehicle.setFuel(1.0F);
}

void wash(const Vehicle &vehicle) {
    vehicle.wash();
}

void makeDirty(const Vehicle &vehicle) {
    menu::natives::vehicleSetDirt.call(vehicle, 1.0F);
}

void setOnWheels(const Vehicle &vehicle) {
    vehicle.putOnGround();
}

/* --- Moving ---------------------------------------------------------------------------------- */

void launch(const Vehicle &vehicle) {
    constexpr Vec3 velocity = {.z = 40.0F};
    vehicle.setVelocity(velocity);
}

void speedUp(const Vehicle &vehicle) {
    constexpr float speed = 15.0F; /* metres per second */
    vehicle.push(vehicle.forward(), speed);
}

void crash(const Vehicle &vehicle) {
    constexpr float speed = 60.0F;
    vehicle.push(vehicle.forward(), speed);
}

void stopAtOnce(const Vehicle &vehicle) {
    vehicle.setVelocity({});
    vehicle.setSpin(0.0F, 0.0F, 0.0F);
}

int32_t trick;

void doTrick(const Vehicle &vehicle) {
    stunts::doTrick(vehicle, trick);
}

/* --- The people in them ---------------------------------------------------------------------- */

constexpr float driveSpeed = 20.0F;
constexpr int32_t driveStyle = 0x104083;

bool isDriver(const Person &person) {
    return menu::natives::pedSeat.call<int32_t>(person) == seats::driver;
}

/* Those in the traffic often go on as if nothing was said. Who still sits there after a while is put beside it. */
class GettingOut {
  public:
    void start(const Person &person, const Vehicle &vehicle) {
        constexpr int32_t atOnce = 16;
        vehicle.setVelocity({});
        menu::natives::pedLeaveVehicle.call(person, 0, atOnce);
        since_ = frameNumber();
        if (!people_.has(person)) {
            people_.add(person);
        }
    }

    /* Every frame. */
    void update() {
        constexpr uint32_t patience = 60;
        if (people_.isEmpty() || frameNumber() - since_ < patience) {
            return;
        }
        for (const Person &person : people_) {
            if (const Vehicle vehicle = person.vehicle()) {
                person.stop();
                person.setPosition(placeBeside(person, vehicle));
            }
        }
        forget();
    }

    void forget() { people_.clear(); }

  private:
    static Vec3 placeBeside(const Person &person, const Vehicle &vehicle) {
        constexpr float step = 1.8F; /* metres */
        const Vec3 position = person.position();
        const Vec3 right = vehicle.right();
        const bool isOnTheRight = (position - vehicle.position()).dot(right) > 0.0F;
        return position + (right * (isOnTheRight ? step : -step));
    }

    FixedList<Person, 32> people_;
    uint32_t since_ = 0;
};

GettingOut gettingOut;

void getOut(const Person &person, const Vehicle &vehicle) {
    gettingOut.start(person, vehicle);
}

void ejectDriver(const Person &person, const Vehicle &vehicle) {
    if (isDriver(person)) {
        getOut(person, vehicle);
    }
}

void driveToPlayer(const Person &person, const Vehicle &vehicle) {
    constexpr float stopDistance = 6.0F; /* metres */
    if (isDriver(person)) {
        menu::natives::pedDriveTo.call(person, vehicle, Player::current().position(), driveSpeed, driveStyle, 1,
                                       stopDistance, stopDistance, 0, 0);
    }
}

void driveAway(const Person &person, const Vehicle &vehicle) {
    if (isDriver(person)) {
        menu::natives::pedDriveAround.call(person, vehicle, driveSpeed, driveStyle, 0);
    }
}

/* The game does not tell who sits in a vehicle, so this asks the people around the player. */
template <void (*act)(const Person &person, const Vehicle &vehicle)> void withRiders() {
    static NearbyPick::Entities vehicles;
    static bool hasFound;
    constexpr float beyond = 10.0F; /* metres, as a vehicle and its driver are not at the same place */
    vehicles = pick.chosen();
    hasFound = false;
    eachNear(EntityKind::Person, static_cast<float>(nearbyPick::radiusRange.max) + beyond, [](const Entity &entity) {
        const Person person = entity.asPerson();
        const Vehicle vehicle = person.vehicle();
        if (vehicle && vehicles.has(vehicle)) {
            act(person, vehicle);
            hasFound = true;
        }
    });
    if (!hasFound) {
        showProblem("Nobody sits in it.");
    }
}

/* --- What stays on --------------------------------------------------------------------------- */

void openDoors(const Vehicle &vehicle, bool on) {
    if (on) {
        devices::openDoors(vehicle);
    } else {
        devices::shutDoors(vehicle);
    }
}

void setLights(const Vehicle &vehicle, bool on) {
    constexpr int32_t asUsual = 0;
    constexpr int32_t alwaysOn = 2;
    menu::natives::vehicleSetLights.call(vehicle, on ? alwaysOn : asUsual);
}

constexpr uint32_t hazardFrames = 20;

/* Only one side can be on, so they take turns. */
void setHazards(const Vehicle &vehicle, bool on) {
    const auto side = static_cast<int32_t>(frameNumber() / hazardFrames % 2);
    menu::natives::vehicleIndicator.call(vehicle, 1 - side, false, 0);
    menu::natives::vehicleIndicator.call(vehicle, side, on, 0);
}

void honk(const Vehicle &vehicle, bool on) {
    constexpr int32_t untilStopped = -1;
    if (on) {
        menu::natives::vehicleHonk.call(vehicle, untilStopped);
    } else {
        menu::natives::vehicleStopHonking.call(vehicle);
    }
}

void setSiren(const Vehicle &vehicle, bool on) {
    menu::natives::vehicleSiren.call(vehicle, on);
}

constexpr uint32_t rainbowFrames = 20;

void showRainbow(const Vehicle &vehicle, bool on) {
    if (on) {
        paintRainbow(vehicle, frameNumber() / rainbowFrames);
    }
}

void protectTyres(const Vehicle &vehicle, bool on) {
    menu::natives::vehicleTyresBurst.call(vehicle, !on);
}

int32_t neon;

void useNeon(const Vehicle &vehicle) {
    devices::setNeon(vehicle, neon);
}

constexpr uint32_t pullFrames = 3;

constinit NearbySwitch frozen(pick, nearbyActs::hold);
constinit NearbySwitch invincible(pick, [](const Entity &entity, bool on) { entity.setInvincible(on); });
constinit NearbySwitch invisible(pick, nearbyActs::setInvisible);
constinit NearbySwitch seeThrough(pick, nearbyActs::setSeeThrough);
constinit NearbySwitch locked(pick, withVehicle<devices::lock>);
constinit NearbySwitch open(pick, withVehicle<openDoors>, NearbySwitch::onlyOnce);
constinit NearbySwitch solidTyres(pick, withVehicle<protectTyres>);
constinit NearbySwitch lit(pick, withVehicle<setLights>);
constinit NearbySwitch blinking(pick, withVehicle<setHazards>, hazardFrames);
constinit NearbySwitch honking(pick, withVehicle<honk>, NearbySwitch::onlyOnce);
constinit NearbySwitch alarm(pick, withVehicle<devices::setAlarm>);
constinit NearbySwitch siren(pick, withVehicle<setSiren>);
constinit NearbySwitch rainbow(pick, withVehicle<showRainbow>, rainbowFrames);
constinit NearbySwitch floating(pick, nearbyActs::floatInPlace, NearbySwitch::everyFrame);
constinit NearbySwitch spinning(pick, nearbyActs::spin, NearbySwitch::everyFrame);
constinit NearbySwitch pulled(pick, nearbyActs::pullToPlayer, pullFrames);

NearbySwitch *const switches[] = {
    &frozen,   &invincible, &invisible, &seeThrough, &locked,  &open,     &solidTyres, &lit,
    &blinking, &honking,    &alarm,     &siren,      &rainbow, &floating, &spinning,   &pulled,
};

/* --- The page -------------------------------------------------------------------------------- */

using nearbyPick::action;
using nearbyPick::needed;

/* An action that is made for vehicles. */
template <void (*use)(const Vehicle &vehicle)> constexpr Item act(const char *label, const OffsetId *needs) {
    return action<pick, withVehicle<use>>(label, needs);
}

constexpr const OffsetId *moveNeeds = needs<nearbyActs::moveNeeds>;
constexpr const OffsetId *partNeeds = needs<needed, Vehicle::partNeeds>;
constexpr auto riderNeeds = listOf<needed, menu::natives::pedSeat>;
constexpr auto getOutNeeds = listOf<riderNeeds, menu::natives::pedLeaveVehicle, natives::pedStopTasks,
                                    natives::entityMove, Entity::velocityNeeds>;
constexpr auto driverNeeds =
    listOf<needed, menu::natives::pedSeat, menu::natives::pedDriveTo, menu::natives::pedDriveAround>;

constexpr Item items[] = {
    nearbyPick::amountItem,
    nearbyPick::placeItem<pick>,
    nearbyPick::radiusItem,
    nearbyPick::who<pick>,
    Section("驾驶"),
    Action("开到我身边", withRiders<driveToPlayer>).needs(needs<driverNeeds>).about("仅适用于有驾驶员的载具"),
    Action("开走", withRiders<driveAway>).needs(needs<driverNeeds>).about("仅适用于有驾驶员的载具"),
    Action("司机下车", withRiders<ejectDriver>).needs(needs<getOutNeeds>).about("司机下车"),
    Action("所有人下车", withRiders<getOut>).needs(needs<getOutNeeds>).about("司机及所有乘客下车"),
    act<speedUp>("Speed up", moveNeeds),
    act<stopAtOnce>("Stop at once", moveNeeds),
    Choice("特技", trick, stunts::trickNames)
        .onConfirm([] { pick.each(withVehicle<doTrick>); })
        .needs(moveNeeds)
        .about("Cross 让载具做到这一点"),
    act<bringVehicle>("Teleport to me", needs<needed, bringVehicleNeeds>),
    act<setOnWheels>("Set on its wheels", needs<needed, natives::vehicleOnGround>)
        .about("对于侧卧或屋顶侧卧的情况"),
    Section("摧毁"),
    act<explode>("Explode", needs<needed, natives::vehicleExplode>),
    action<pick, nearbyActs::setOnFire>("Set on fire", needs<nearbyActs::burnNeeds>),
    action<pick, nearbyActs::putOut>("Put out the fire", needs<nearbyActs::burnNeeds>),
    act<launch>("Launch into the sky", moveNeeds),
    act<crash>("Crash it", moveNeeds).about("非常快地向前射击"),
    act<killEngine>("Break the engine", needs<needed, natives::vehicleSetEngineHealth>).foundBy("kill"),
    act<devices::burstTyres>("Burst the tyres", needs<needed, menu::natives::vehicleBreak>),
    act<devices::smashWindows>("Smash the windows", needs<needed, menu::natives::vehicleSmashWindow>),
    act<devices::wreckBody>("Wreck the body", needs<needed, menu::natives::vehicleBreak>)
        .foundBy("destroy")
        .about("它仍然可以行驶，但看起来像是经历了一次严重的碰撞之后"),
    act<emptyFuel>("Empty the tank", needs<needed, natives::vehicleSetFuel>).foundBy("fuel gas"),
    Section("修复"),
    act<repairVehicle>("Repair", needs<needed, Vehicle::repairNeeds>).about("和新的一样好"),
    act<refuel>("Refuel", needs<needed, natives::vehicleSetFuel>),
    act<wash>("Wash", needs<needed, natives::vehicleWash>),
    Section("外观"),
    act<paintRandomly>("Random colour", partNeeds),
    act<customise>("Random look", partNeeds).about("随机零件、随机颜色和最佳性能"),
    act<maxOut>("Max out", partNeeds).about("最好的零件和镀铬"),
    Choice("霓虹底盘灯", neon, devices::neonNames)
        .color(devices::neonColorOf)
        .onConfirm([] { pick.each(withVehicle<useNeon>); })
        .needs(partNeeds)
        .about("×键穿上它"),
    act<makeDirty>("Make it dirty", needs<needed, menu::natives::vehicleSetDirt>),
    act<devices::lowerWindows>("Roll down the windows", needs<needed, menu::natives::vehicleLowerWindows>),
    act<devices::raiseWindows>("Roll up the windows", needs<needed, menu::natives::vehicleRaiseWindow>),
    NearbySwitch::item<rainbow>("Rainbow paint", partNeeds),
    NearbySwitch::item<seeThrough>("See-through", needs<nearbyActs::seeThroughNeeds>),
    NearbySwitch::item<invisible>("Invisible", needs<needed, natives::entityVisible>),
    Section("开关"),
    NearbySwitch::item<frozen>("Freeze", needs<needed, menu::natives::entityHold>)
        .about("它停留在原处，也在空中"),
    NearbySwitch::item<invincible>("Invincible", needs<needed, Entity::invincibleNeeds>).about("没有什么可以损坏它"),
    NearbySwitch::item<solidTyres>("Bulletproof tyres", needs<needed, menu::natives::vehicleTyresBurst>)
        .about("没有什么可以击碎他们"),
    NearbySwitch::item<locked>("Lock the doors", needs<needed, menu::natives::vehicleLock>)
        .about("没人能进去，连你也不能进去"),
    NearbySwitch::item<open>("Open the doors",
                             needs<needed, menu::natives::vehicleOpenDoor, menu::natives::vehicleShutDoor>),
    NearbySwitch::item<lit>("Headlights on", needs<needed, menu::natives::vehicleSetLights>),
    NearbySwitch::item<blinking>("Hazard lights", needs<needed, menu::natives::vehicleIndicator>),
    NearbySwitch::item<honking>("Honk", needs<needed, menu::natives::vehicleHonk, menu::natives::vehicleStopHonking>),
    NearbySwitch::item<alarm>("Alarm", needs<needed, menu::natives::vehicleStartAlarm, menu::natives::vehicleSetAlarm>),
    NearbySwitch::item<siren>("Siren", needs<needed, menu::natives::vehicleSiren>),
    NearbySwitch::item<floating>("No gravity", moveNeeds).foundBy("zero").about("它漂浮在它所在的地方"),
    NearbySwitch::item<spinning>("Spin", moveNeeds),
    NearbySwitch::item<pulled>("Pull to me", moveNeeds).about("它飞向你并停在 5 m 外"),
    Section("其他"),
    action<pick, nearbyActs::remove>("Remove", needs<needed, Entity::removeNeeds>).about("把它带离世界"),
};

void frame() {
    pick.update(items);
    gettingOut.update();
    NearbySwitch::updateAll(switches);
}

void init() {
    pick.forget();
    gettingOut.forget();
    NearbySwitch::forgetAll(switches);
}

bool stop() {
    NearbySwitch::switchOffAll(switches);
    return true;
}

} // namespace

const Feature nearbyVehiclesFeature = {.init = init, .frame = frame, .stop = stop};

const Page nearbyVehiclesPage = {
    .title = "附近载具",
    .items = items,
    .opened = [](const Page & /*page*/) { pick.open(); },
};
