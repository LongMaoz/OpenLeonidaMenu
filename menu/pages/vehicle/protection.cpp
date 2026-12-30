#include "vehicle/crowd.hpp"
#include "vehicle/theft.hpp"
#include "vehicle/vehicle.hpp"

using namespace ol;

namespace {

bool godMode;
bool noDents;
bool bulletproofTyres;
bool infiniteFuel;
bool repairsOnEntering;
bool fillsOnEntering;
bool washesOnEntering;

void applyNoDents(const Entity &vehicle, bool on) {
    menu::natives::vehicleDents.call(vehicle, !on);
    menu::natives::vehicleSolid.call(vehicle, on);
    menu::natives::vehicleBreakable.call(vehicle, !on);
    menu::natives::vehicleSolidParts.call(vehicle, on);
    menu::natives::vehicleSoft.call(vehicle, !on);
}

void applyFuel(const Entity &vehicle, bool on) {
    if (on) {
        vehicle.asVehicle().setFuel(1.0F);
    }
}

EntitySwitch switches[] = {
    {godMode, [](const Entity &vehicle, bool on) { vehicle.setInvincible(on); }},
    {noDents, applyNoDents},
    {bulletproofTyres, [](const Entity &vehicle, bool on) { menu::natives::vehicleTyresBurst.call(vehicle, !on); }},
    {infiniteFuel, applyFuel},
};

void frame() {
    const Vehicle vehicle = Player::current().vehicle();
    for (EntitySwitch &each : switches) {
        each.update(vehicle);
    }
}

constexpr Events events = {
    .vehicleEntered =
        [](const Vehicle &vehicle) {
            if (repairsOnEntering) {
                repairVehicle(vehicle);
            }
            if (fillsOnEntering) {
                vehicle.setFuel(1.0F);
            }
            if (washesOnEntering) {
                vehicle.wash();
            }
        },
};

const Setting settings[] = {
    {"vehicle_god_mode", godMode, false},         {"no_visual_damage", noDents, false},
    {"car_forcefield", crowd::forcefield, false}, {"bulletproof_tyres", bulletproofTyres, false},
    {"infinite_fuel", infiniteFuel, false},       {"repair_on_entering", repairsOnEntering, false},
    {"fill_on_entering", fillsOnEntering, false}, {"wash_on_entering", washesOnEntering, false},
};

constexpr Item items[] = {
    Toggle("无外观损伤", noDents)
        .needs(needs<menu::natives::vehicleDents, menu::natives::vehicleSolid, menu::natives::vehicleBreakable,
                     menu::natives::vehicleSolidParts, menu::natives::vehicleSoft>)
        .about("无凹痕，无零件脱落"),
    Toggle("防弹轮胎", bulletproofTyres)
        .needs(needs<menu::natives::vehicleTyresBurst>)
        .about("没有什么可以击碎他们"),
    Toggle("无限燃油", infiniteFuel)
        .needs(needs<natives::vehicleSetFuel>)
        .about("油箱或装料永远不会空"),
    Toggle("自动翻正", autoFlip)
        .foundBy("auto")
        .needs(needs<uprightNeeds>)
        .about("当载具侧放或车顶侧放时，将载具放在车轮上"),
    Section("进入载具时"),
    Toggle("上车时修复", repairsOnEntering)
        .needs(needs<Vehicle::repairNeeds>)
        .about("每辆车都像新的一样，甚至是你从街上买来的"),
    Toggle("上车时加满", fillsOnEntering)
        .needs(needs<natives::vehicleSetFuel>)
        .about("充满的油箱或装料；无限燃油让您在驾驶时保持满载"),
    Toggle("上车时清洗", washesOnEntering)
        .needs(needs<natives::vehicleWash>)
        .about("您乘坐的每辆车都是干净的"),
};

constexpr Item stealItems[] = {
    Toggle("偷取上锁载具", opensLocked)
        .foundBy("cars")
        .needs(needs<openNeeds>)
        .about("12m以内的打开启动无需破解；关闭再次锁定它们"),
    Toggle("无警察追踪器", noTracker)
        .needs(needs<Vehicle::partNeeds>)
        .about("警察无法通过追踪器找到您驾驶的载具"),
    Action("移除附近追踪器", removeNearbyTrackers)
        .needs(needs<Vehicle::partNeeds, nearbyNeeds>)
        .about("来自 150 m 范围内的所有载具以及您所在的载具"),
};

constexpr Item vehicleGodItems[] = {
    Toggle("上帝模式", godMode)
        .needs(needs<natives::entityInvincible>)
        .about("您所在的载具不会被损坏"),
};

constexpr Item carForcefieldItems[] = {
    Toggle("载具力场", crowd::forcefield)
        .foundBy("car force field")
        .needs(needs<crowdNeeds>)
        .about("当您开车时，前方的载具会飞出让路"),
};

} // namespace

/* The game does not repair a vehicle that cannot be damaged, so a repair ends that. */
void repairVehicle(const Vehicle &vehicle) {
    vehicle.repair();
    if (godMode) {
        vehicle.setInvincible(true);
    }
}

const Feature protectionFeature = {.settings = settings, .frame = frame, .events = &events};

const Page protectionPage = {.title = "保护", .items = items};

const Rows stealRows = stealItems;
const Rows vehicleGodRows = vehicleGodItems;
const Rows carForcefieldRows = carForcefieldItems;
