#include "vehicle/vehicle.hpp"

#include "common/game_lists.hpp"

using namespace ol;

namespace {

bool hasTrailer(const Vehicle &vehicle) {
    return vehicle && menu::natives::vehicleHasTrailer.call<bool>(vehicle);
}

Vehicle nearestTrailer() {
    constexpr float reach = 30.0F; /* metres */
    static Vehicle nearest;
    static float best;
    nearest = {};
    best = reach;
    eachNear(EntityKind::Vehicle, reach, [](const Entity &entity) {
        const Player player = Player::current();
        const Vehicle vehicle = entity.asVehicle();
        const float distance = vehicle.distanceTo(player);
        if (distance < best && vehicle != player.lastVehicle() && vehicle.seatCount() == 0) {
            nearest = vehicle;
            best = distance;
        }
    });
    return nearest;
}

void showResult() {
    if (hasTrailer(Player::current().lastVehicle())) {
        showHelp("拖车已连接。");
    } else {
        showProblem("The trailer does not fit on this vehicle.");
    }
}

void attach() {
    const Vehicle vehicle = Player::current().lastVehicle();
    if (!vehicle) {
        showProblem("Get in a vehicle first.");
        return;
    }
    if (hasTrailer(vehicle)) {
        showProblem("There is a trailer on this vehicle already.");
        return;
    }
    const Vehicle trailer = nearestTrailer();
    if (!trailer) {
        showProblem("There is no trailer close to you.");
        return;
    }
    menu::natives::vehicleAttachTrailer.call(vehicle, trailer, 0);
    Scheduler::later({.frames = 30}, showResult);
}

void detach() {
    const Vehicle vehicle = Player::current().lastVehicle();
    if (hasTrailer(vehicle)) {
        menu::natives::vehicleDetachTrailer.call(vehicle);
    } else {
        showProblem("There is no trailer on this vehicle.");
    }
}

extern Page trailersPage;

void openTrailers(const Page & /*page*/) {
    static Catalog trailers;
    trailers = {
        .groups = vehicleGroups(),
        .choose = [](const CatalogEntry &entry) { spawnTrailer(vehicleOf(entry)); },
        .needs = needs<vehicleNeeds>,
    };
    trailers.openGroup(trailersPage, static_cast<int32_t>(VehicleKind::Trailer));
}

Page trailersPage = {.title = "获取拖车", .opened = openTrailers};

constexpr Item trailerItems[] = {
    Action("连接最近拖车", attach)
        .needs(needs<menu::natives::vehicleAttachTrailer, menu::natives::vehicleHasTrailer, nearbyNeeds>)
        .about("30m以内的拖车；并非每辆车都能牵引每辆拖车"),
    Action("断开拖车", detach)
        .needs(needs<menu::natives::vehicleDetachTrailer, menu::natives::vehicleHasTrailer>)
        .about("让我们离开你身后的拖车"),
    Submenu("获取拖车", trailersPage)
        .foundBy("spawn")
        .about("将其放在您前方 10 m 处，您留在车内"),
};

} // namespace

const Rows trailerRows = trailerItems;
