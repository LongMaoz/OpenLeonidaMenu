#include "vehicle/vehicle.hpp"

#include "common/game_lists.hpp"
#include "common/new_vehicle.hpp"
#include "common/spawned.hpp"
#include "vehicle/looks.hpp"
#include "vehicle/tuning.hpp"

using namespace ol;

namespace {

bool spawnInside;
bool deletePrevious;
bool spawnInAir;
bool randomStyle;
bool customised;
bool isClean;

Vehicle lastSpawned;
VehiclePart savedParts[mostWornParts]; /* for the vehicle that is loading */
int32_t savedPartCount;
Task dressing;
Spawned<Vehicle, 8> shots;
Vec3 shotVelocity;

bool isAircraft(VehicleModel model) {
    const VehicleInfo *info = infoOf(model);
    return info && (info->kind == VehicleKind::Helicopter || info->kind == VehicleKind::Plane);
}

bool startsInAir(VehicleModel model) {
    return spawnInAir && spawnInside && isAircraft(model);
}

/* Some metres ahead of the player, and a bit above the ground, which a slope would otherwise hide a part of. */
VehicleRequest requestAhead(VehicleModel model, float distance) {
    constexpr Vec3 above = {.z = 1.0F};
    const Player player = Player::current();
    const Vec3 forward = player.forward();
    return {
        .model = model,
        .position = alongGround(player.position(), forward.horizontal() * distance) + above,
        .forward = forward,
    };
}

void startFlying(const Vehicle &vehicle) {
    constexpr float speed = 50.0F; /* metres per second */
    vehicle.startEngine();
    vehicle.setVelocity(vehicle.forward() * speed);
}

/* Tells the player when there is no new vehicle. */
void showResult(const Vehicle & /*vehicle*/, VehicleResult result) {
    if (result == VehicleResult::NotLoaded) {
        showProblem("The vehicle did not load. Try again.");
    } else if (result == VehicleResult::Refused) {
        showProblem("The game did not accept this vehicle.");
    }
}

void dress(const Vehicle &vehicle) {
    if (!vehicle) {
        return;
    }
    if (savedPartCount > 0) {
        vehicle.wear({savedParts, savedPartCount});
    } else if (customised) {
        customise(vehicle);
    } else if (randomStyle) {
        paintRandomly(vehicle);
    }
}

void spawned(const Vehicle &vehicle, VehicleResult result) {
    showResult(vehicle, result);
    if (!vehicle) {
        return;
    }
    const Vehicle previous = lastSpawned;
    lastSpawned = vehicle;
    if (spawnInside) {
        Player::current().enter(vehicle);
    }
    dressing = onceFinished([vehicle, previous] {
        if (deletePrevious) {
            previous.remove(); /* the player sat in it until now */
        }
        dress(vehicle);
    });
    if (startsInAir(static_cast<VehicleModel>(vehicle.model()))) {
        startFlying(vehicle);
    }
}

void deleteLast() {
    if (!lastSpawned.remove()) {
        showProblem("There is nothing to remove, or you are in it.");
    }
}

LastUsed lastVehicles;

constexpr Setting settings[] = {
    {"last_vehicles", lastVehicles.numbers()},
    {"spawn_inside", spawnInside, true},
    {"delete_previous", deletePrevious, true},
    {"spawn_in_air", spawnInAir, false},
    {"spawn_random_style", randomStyle, false},
    {"spawn_customised", customised, false},
    {"spawn_clean", isClean, true},
};

void chooseVehicle(const CatalogEntry &entry) {
    const VehicleModel model = vehicleOf(entry);
    lastVehicles.add(entry);
    spawnVehicle(model, isClean ? cleanLookOf(model) : VehicleVariant{});
}

void openGroups(const Page & /*page*/) {
    static Catalog vehicles;
    vehicles = {
        .groups = vehicleGroups(),
        .choose = chooseVehicle,
        .needs = needs<vehicleNeeds>,
        .usesFoundBy = true, /* a search for a make lists its vehicles here, and not once more for each other list */
        .lastUsed = &lastVehicles,
    };
    vehicles.open(spawnPage);
}

constexpr Item optionItems[] = {
    Toggle("让我坐进去", spawnInside).foundBy("spawn inside warp").about("您坐在您获得的每辆车中"),
    Toggle("飞行器空中启动", spawnInAir)
        .foundBy("spawn")
        .needs(needs<natives::entitySetVelocity, natives::vehicleKeepEngine, natives::vehicleStartEngine>)
        .about("它们从 100 米高的地方开始飞行；需要把我放进去"),
    Toggle("移除前一个", deletePrevious)
        .foundBy("delete previous spawn")
        .about("当您获得一辆新车时，您获得的最后一辆车就会消失"),
    Toggle("随机颜色", randomStyle)
        .needs(needs<Vehicle::partNeeds>)
        .about("您获得的每辆车都有随机颜色"),
    Toggle("随机部件", customised)
        .foundBy("customised customized")
        .needs(needs<Vehicle::partNeeds>)
        .about("也是随机颜色和最佳性能"),
    Toggle("清洁载具", isClean)
        .foundBy("cars dirt")
        .about("无污垢、铁锈或公司徽标；现成的版本保留其版本"),
};

constexpr Item deleteSpawnItems[] = {
    Action("移除我最后获得的载具", deleteLast)
        .foundBy("delete spawned")
        .needs(needs<Entity::removeNeeds>)
        .about("不是当你坐在里面的时候"),
};

} // namespace

void spawnVehicle(VehicleModel model, const VehicleVariant &look, List<const VehiclePart> parts) {
    constexpr float distance = 6.0F; /* metres */
    constexpr Vec3 sky = {.z = 100.0F};
    VehicleRequest request = requestAhead(model, distance);
    request.look = look;
    if (startsInAir(model)) {
        request.inTheAir = true;
        request.position += sky;
    }
    if (!requestVehicle(request, spawned)) {
        return;
    }
    dressing.cancel();
    savedPartCount = 0;
    for (const VehiclePart &part : parts) {
        savedParts[savedPartCount++] = part;
    }
    if (deletePrevious) {
        lastSpawned.remove();
    }
}

void spawnTrailer(VehicleModel model) {
    constexpr float distance = 10.0F; /* metres */
    requestVehicle(requestAhead(model, distance), showResult);
}

void shootVehicle(VehicleModel model, const Vec3 &from, const Vec3 &velocity) {
    const VehicleRequest request = {.model = model, .position = from, .forward = velocity, .inTheAir = true};
    const bool isAccepted = requestVehicle(request, [](const Vehicle &vehicle, VehicleResult /*result*/) {
        if (vehicle) {
            vehicle.setVelocity(shotVelocity);
            shots.add(vehicle);
        }
    });
    if (isAccepted) {
        shotVelocity = velocity;
    }
}

const Feature spawnFeature = {.settings = settings, .init = [] { lastSpawned = {}; }};

Page spawnPage = {.title = "所有载具", .opened = openGroups, .keepsRows = true};

const Page spawnOptionsPage = {.title = "获得载具时", .items = optionItems};

const Rows deleteSpawnRows = deleteSpawnItems;
