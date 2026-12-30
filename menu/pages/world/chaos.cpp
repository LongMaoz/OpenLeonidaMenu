#include "common/fight.hpp"
#include "teleport/teleport.hpp"
#include "world/blood.hpp"
#include "world/fans.hpp"
#include "world/ped_chaos.hpp"
#include "world/world.hpp"
#include "world/zombies.hpp"

using namespace ol;

namespace {

constexpr float safeDistance = 15.0F; /* metres; no blast closer to the player */
constexpr float farDistance = 60.0F;
constexpr float launchRadius = 80.0F;

bool isEvery(uint32_t frames) {
    return frameNumber() % frames == 0;
}

/* --- What can happen ------------------------------------------------------------------------- */

void launch(const Entity &entity) {
    constexpr Vec3 up = {.z = 1.0F};
    constexpr float speed = 35.0F; /* metres per second */
    if (entity.kind() == EntityKind::Person) {
        knockOverAt(entity.position());
    }
    entity.push(up, speed);
}

void launchAll() {
    eachNear(EntityKind::Vehicle, launchRadius, launch);
    eachNear(EntityKind::Person, launchRadius, launch);
}

/* A random one of the people around, who is not too close. */
Person findVictim() {
    static int32_t found;
    static Person victim;
    found = 0;
    victim = {};
    eachNear(EntityKind::Person, farDistance, [](const Entity &entity) {
        const Person person = entity.asPerson();
        if (person.distanceTo(Player::current()) >= safeDistance && person.isStreetLife() && person.isOut() &&
            person.isAlive()) {
            found++;
            if (randomBelow(found) == 0) {
                victim = person;
            }
        }
    });
    return victim;
}

Vec3 randomPlace() {
    return randomAround(Player::current().position(), safeDistance, farDistance);
}

/* Better at somebody than just on the street. */
Vec3 findTarget() {
    const Person victim = findVictim();
    return victim ? victim.position() : randomPlace();
}

void strike(const Vec3 &position) {
    menu::natives::lightning.call();
    explodeByNobodyAt(position, ExplosionKind::Lightning, 1.0F);
}

void strikeAim() {
    constexpr float reach = 300.0F; /* metres */
    RayEnd end;
    if (cameraRay(reach, end) && end.hit) {
        strike(end.position);
    } else {
        showProblem("Look at something closer.");
    }
}

void jumpAround() {
    constexpr float nearest = 25.0F;
    constexpr float farthest = 60.0F;
    if (!Player::isTeleporting()) {
        Player::teleport(randomAround(Player::current().position(), nearest, farthest), Arrival::Ground);
    }
}

/* --- Chaos mode ------------------------------------------------------------------------------ */

bool chaosOn;
int32_t chaosSeconds; /* between two events */

uint32_t slowUntil; /* frame */

void slowDown() {
    constexpr uint32_t slowFrames = 90;
    slowUntil = frameNumber() + slowFrames;
}

constexpr void (*events[])() = {
    launchAll,
    [] { strike(randomPlace()); },
    [] { explodeByNobodyAt(findTarget(), ExplosionKind::Rocket, 1.0F); },
    [] { explodeByNobodyAt(findTarget(), ExplosionKind::Molotov, 1.0F); },
    [] { eachNear(EntityKind::Vehicle, launchRadius, cutEngine); },
    slowDown,
};

void updateChaos() {
    constexpr uint32_t framesPerSecond = 30;
    static uint32_t nextEvent;
    const uint32_t now = frameNumber();
    if (now < slowUntil) {
        World::slowDown(0.5F);
    }
    if (!chaosOn) {
        nextEvent = now + framesPerSecond;
    } else if (now >= nextEvent) {
        nextEvent = now + (static_cast<uint32_t>(chaosSeconds) * framesPerSecond);
        events[randomBelow(count(events))]();
    }
}

/* --- Blasts at the waypoint ------------------------------------------------------------------ */

constexpr float blastRadius = 25.0F; /* metres */

/* The map has no height, so the blasts are at the player's, or above it. Returns false without a waypoint. */
bool blastWaypoint(ExplosionKind kind, float radius, float height) {
    const Vec3 player = Player::current().position();
    Vec3 waypoint;
    if (!findWaypoint(waypoint)) {
        return false;
    }
    waypoint.z = player.z + height;
    const Vec3 place = randomAround(waypoint, 0.0F, radius);
    if (place.distance(player) > safeDistance) {
        explodeByNobodyAt(place, kind, 1.0F);
    }
    return true;
}

/* A wide ring on the ground, and a column that grows out of it. */
class Nuke {
  public:
    void start() {
        if (blastWaypoint(ExplosionKind::Plane, 1.0F, 0.0F)) {
            blastsLeft_ = blasts;
        } else {
            showProblem("Set a waypoint on the map first.");
        }
    }

    void update() {
        constexpr float coreRadius = 5.0F;
        constexpr float columnHeight = 45.0F;
        constexpr uint32_t framesBetween = 3;
        if (blastsLeft_ == 0 || !isEvery(framesBetween)) {
            return;
        }
        blastsLeft_--;
        const float grown = 1.0F - (static_cast<float>(blastsLeft_) / static_cast<float>(blasts));
        blastWaypoint(ExplosionKind::Plane, blastRadius * grown, 0.0F);
        blastWaypoint(ExplosionKind::Plane, coreRadius, columnHeight * grown);
    }

  private:
    static constexpr int32_t blasts = 24;
    int32_t blastsLeft_ = 0;
};

Nuke nuke;

/* --- The page -------------------------------------------------------------------------------- */

bool massacre;
bool jumping;
bool waypointBlasts;
bool launching;
bool storm;

void frame() {
    updateChaos();
    nuke.update();
    if (massacre && isEvery(15)) {
        if (const Person victim = findVictim()) {
            killEntity(victim);
        }
    }
    if (jumping && isEvery(90)) {
        jumpAround();
    }
    if (waypointBlasts && isEvery(20)) {
        blastWaypoint(ExplosionKind::Rocket, blastRadius, 0.0F);
    }
    if (launching && isEvery(60)) {
        launchAll();
    }
    if (storm && isEvery(90)) {
        strike(findTarget());
    }
}

constexpr IntRange chaosRange = {.min = 5, .max = 120, .step = 5, .initial = 20};

constexpr Setting settings[] = {
    {"chaos_every", chaosSeconds, chaosRange},
};

constexpr auto launchNeeds = listOf<nearbyNeeds, Entity::velocityNeeds, natives::explosion>;
constexpr auto strikeNeeds = listOf<menu::natives::lightning, natives::explosion>;
constexpr const OffsetId *waypointNeeds = needs<natives::explosion, menu::addresses::waypoint>;

constexpr Item lightningItems[] = {
    Action("雷击", strikeAim)
        .needs(needs<strikeNeeds, cameraRayNeeds>)
        .about("击中您所看到的地方，最远可达 300 m"),
    Toggle("雷暴", storm)
        .needs(needs<strikeNeeds, nearbyNeeds>)
        .about("每 3 秒闪电就会击中你周围的人"),
};

constexpr Item chaosItems[] = {
    Toggle("混乱模式", chaosOn)
        .needs(needs<launchNeeds, strikeNeeds, natives::vehicleStartEngine>)
        .about("不好的事情一次又一次发生，例如闪电或爆炸"),
    Number("混乱间隔", chaosSeconds, chaosRange, " s").partOf(chaosOn).about("两个事件之间的时间"),
    Choice("狂暴行人", pedChaos::choice, pedChaos::names)
        .foundBy("ped chaos riot")
        .needs(needs<nearbyNeeds, fightNeeds>)
        .about("暴动：人们互相打斗；攻击性：他们攻击你；清除：两者"),
    Action("武装附近人物", pedChaos::armNearby)
        .foundBy("peds weapons")
        .needs(needs<nearbyNeeds, Inventory::weaponNeeds>)
        .about("60 m 范围内步行的每个人都配有枪"),
    Choice("血迹", blood::amount, blood::names)
        .needs(needs<bloodNeeds>)
        .about("当一个人受伤时会有多少"),
    Toggle("屠杀", massacre)
        .needs(needs<nearbyNeeds, natives::entitySetHealth>)
        .about("60m以内的人陆续死去，但离你较近的人却不会"),
    Toggle("随机传送", jumping)
        .foundBy("jump around")
        .needs(needs<Player::teleportNeeds>)
        .about("每 3 秒带您前往 25 至 60 m 外的随机地点"),
    Toggle("周围粉丝", fansOn).needs(needs<fansNeeds>).about("附近的人跑向你并欢呼"),
};

constexpr Item bigBangItems[] = {
    Action("将一切射向天空", launchAll)
        .needs(needs<launchNeeds>)
        .about("80 m 范围内的所有载具和人员，一次"),
    Toggle("持续发射一切", launching)
        .needs(needs<launchNeeds>)
        .about("80 m 内的所有物体每 2 秒再次飞起"),
    Action("核爆导航点", [] { nuke.start(); })
        .needs(waypointNeeds)
        .about("地图上你的路径点发生大爆炸"),
    Toggle("导航点爆炸", waypointBlasts).needs(waypointNeeds).about("火箭在你的航点周围不断爆炸"),
};

constexpr Item zombieItems[] = {
    Toggle("僵尸模式", zombies::isOn).needs(needs<zombieNeeds>).about("僵尸从四面八方涌来攻击你"),
    Number("僵尸数量上限", zombies::most, zombies::mostRange)
        .partOf(zombies::isOn)
        .about("可以同时有多少个"),
    Choice("新僵尸速度", zombies::spawnSpeed, zombies::spawnSpeedNames)
        .partOf(zombies::isOn)
        .about("新的来得有多快"),
    Choice("难度", zombies::difficulty, zombies::difficultyNames)
        .partOf(zombies::isOn)
        .about("越坚硬的僵尸拥有越多的生命值；噩梦的速度也更快"),
};

} // namespace

const Feature chaosFeature = {.settings = settings, .frame = frame};

const Rows lightningRows = lightningItems;
const Rows chaosRows = chaosItems;
const Rows bigBangRows = bigBangItems;
const Rows zombieRows = zombieItems;
