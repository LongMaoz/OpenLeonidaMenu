#include "self/self.hpp"

#include "common/fight.hpp"

using namespace ol;

namespace {

enum class Force : uint8_t {
    None,
    Push,
    Destroy,
    PushAndDestroy,
};

int32_t forcefield;
int32_t pushSpeed;    /* metres per second */
int32_t vehicleRange; /* metres */
int32_t personRange;
constexpr const char *names[] = {"关闭", "推开", "摧毁", "推开并摧毁", nullptr};

void push(const Entity &entity) {
    const auto speed = static_cast<float>(pushSpeed);
    const Vec3 upwards = {.z = speed / 4.0F};
    const Vec3 away = (entity.position() - Player::current().position()).horizontal();
    if (away.lengthSquared() > 0.0F) {
        entity.setVelocity((away.normalized() * speed) + upwards);
    }
}

void pushPerson(const Entity &person) {
    knockOverAt(person.position());
    push(person);
}

/* One that is close goes away first, or the blast would kill the player. */
void destroyVehicle(const Entity &vehicle) {
    constexpr float blastRadius = 9.0F; /* metres */
    if (vehicle.distanceTo(Player::current()) < blastRadius) {
        push(vehicle);
    } else {
        killEntity(vehicle);
    }
}

void throwVehicle(const Entity &vehicle) {
    push(vehicle);
    destroyVehicle(vehicle);
}

/* The dead fly too. */
void throwPerson(const Entity &person) {
    killEntity(person);
    push(person);
}

struct Effect {
    void (*onVehicle)(const Entity &vehicle);
    void (*onPerson)(const Entity &person);
};

Effect effectOf(Force force) {
    switch (force) {
    case Force::Destroy:
        return {.onVehicle = destroyVehicle, .onPerson = killEntity};
    case Force::PushAndDestroy:
        return {.onVehicle = throwVehicle, .onPerson = throwPerson};
    default:
        return {.onVehicle = push, .onPerson = pushPerson};
    }
}

void frame() {
    constexpr uint32_t framesBetween = 10;
    const auto force = static_cast<Force>(forcefield);
    if (force == Force::None || frameNumber() % framesBetween != 0) {
        return;
    }
    const Effect effect = effectOf(force);
    eachNear(EntityKind::Vehicle, static_cast<float>(vehicleRange), effect.onVehicle);
    eachNear(EntityKind::Person, static_cast<float>(personRange), effect.onPerson);
}

constexpr IntRange speedRange = {.min = 5, .max = 60, .step = 5, .initial = 20};
constexpr IntRange vehicleRanges = {.min = 5, .max = 50, .step = 5, .initial = 20};
constexpr IntRange personRanges = {.min = 2, .max = 50, .step = 2, .initial = 6};

constexpr Setting settings[] = {
    {"forcefield_speed", pushSpeed, speedRange},
    {"forcefield_vehicles", vehicleRange, vehicleRanges},
    {"forcefield_people", personRange, personRanges},
};

bool isForcefieldOn() {
    return forcefield != 0;
}

constexpr Item forcefieldItems[] = {
    Choice("力场", forcefield, names)
        .foundBy("force field")
        .needs(needs<nearbyNeeds, natives::entitySetVelocity, natives::vehicleExplode, natives::entitySetHealth,
                     natives::explosion>)
        .about("适用于您周围的载具和人员"),
    Number("载具范围", vehicleRange, vehicleRanges, " 米")
        .partOf(isForcefieldOn)
        .about("停放距离超过约20m的载具不移动"),
    Number("人物范围", personRange, personRanges, " 米")
        .partOf(isForcefieldOn)
        .about("人们必须离得有多近才能感受到它"),
    Number("推动速度", pushSpeed, speedRange, " m/s")
        .partOf([] {
            return forcefield == static_cast<int32_t>(Force::Push) ||
                   forcefield == static_cast<int32_t>(Force::PushAndDestroy);
        })
        .about("Push 有多狠才把它们扔掉"),
};

} // namespace

const Feature forcefieldFeature = {.settings = settings, .frame = frame};

const Rows forcefieldRows = forcefieldItems;
