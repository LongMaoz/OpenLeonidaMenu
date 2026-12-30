#include "vehicle/vehicle.hpp"

#include "common/lowest_is.hpp"
#include "vehicle/crowd.hpp"
#include "vehicle/diving.hpp"
#include "vehicle/handling.hpp"
#include "vehicle/speedometer.hpp"

using namespace ol;

namespace {

/* The height of the middle of a vehicle while its wheels are on the ground, at most. */
constexpr float onGround = 1.5F;
constexpr Vec3 up = {.z = 1.0F};

bool nitro;
bool endlessNitro;
bool jump;
bool flying;
int32_t flyingSpeed; /* km/h */
int32_t throttleSpeed;
bool stickToGround;
int32_t gravityChoice;
bool slowJumps;
bool airDrive;
bool waterDrive;
bool seaFloorDrive;
Diving diving;
int32_t lift;

constexpr const OffsetId *nitrousNeeds = needs<menu::natives::vehicleHasNitrous, menu::natives::vehicleSetNitrous>;

constexpr const char *gravityNames[] = {"普通", "月球重力", "火星重力", "低", "大", nullptr};
constexpr float gravities[] = {1.0F, 0.165F, 0.378F, 0.5F, 2.0F};
static_assert(count(gravityNames) == count(gravities) + 1, "one name for each gravity");

void boost() {
    constexpr float speed = 20.0F; /* metres per second */
    if (const Vehicle vehicle = Player::current().vehicle()) {
        vehicle.push(vehicle.forward(), speed);
    } else {
        showProblem("Get in a vehicle first.");
    }
}

void useNitro(const Vehicle &vehicle) {
    constexpr float power = 30.0F; /* metres per second, in each second */
    constexpr float lasts = 4.0F;  /* seconds */
    constexpr float refill = 12.0F;
    static float left = lasts;
    const float seconds = frameSeconds();
    if (endlessNitro) {
        left = lasts;
    }
    if (!padInput().isHeld(buttons::l3)) {
        left = clamp(left + (seconds * lasts / refill), 0.0F, lasts);
    } else if (left > 0.0F) {
        left -= seconds;
        vehicle.push(vehicle.forward(), power * seconds);
    }
}

/* The tank that the game itself gives some vehicles. */
void refillNitrous(const Vehicle &vehicle) {
    if (menu::natives::vehicleHasNitrous.call<bool>(vehicle)) {
        menu::natives::vehicleSetNitrous.call(vehicle, 1.0F);
    }
}

/* Turns the velocity to where the camera looks while it gets faster. The camera behind a vehicle always looks a
 * bit down, so this aims higher. */
void fly(const Vehicle &vehicle) {
    constexpr float power = 40.0F;
    constexpr Vec3 higher = {.z = 0.25F};
    const Vec3 forward = cameraForward() + higher;
    const float most = static_cast<float>(flyingSpeed) / kmh;
    const float now = clamp(vehicle.velocity().dot(forward), 0.0F, most);
    vehicle.setVelocity(forward * clamp(now + (power * frameSeconds()), 0.0F, most));
}

/* Faster than the engine alone, while R2 is held. */
void helpThrottle(const Vehicle &vehicle) {
    constexpr float power = 15.0F;
    const float speed = vehicle.velocity().horizontalLength() * kmh;
    if (padInput().isHeld(buttons::r2) && speed < static_cast<float>(throttleSpeed)) {
        vehicle.push(vehicle.forward(), power * frameSeconds());
    }
}

void pushDown(const Vehicle &vehicle) {
    constexpr float power = 25.0F;
    constexpr float highest = 4.0F; /* metres */
    const float height = vehicle.height();
    if (height > onGround && height < highest) {
        vehicle.push(up, -power * frameSeconds());
    }
}

/* Wheels do nothing up there, so the buttons work on the vehicle itself. */
void driveAt(const Vehicle &vehicle, float height) {
    constexpr float power = 15.0F;
    constexpr float follow = 2.0F;    /* how fast it gets back to its height, for each metre it is off */
    constexpr float turnSpeed = 1.2F; /* radians per second */
    constexpr float deadZone = 12.0F;
    constexpr float stickMost = 127.0F;
    const Input &input = padInput();
    const Vec3 nose = vehicle.forward();
    const Vec3 forward = nose.horizontal().normalized();
    const Vec3 now = vehicle.velocity();
    float speed = now.dot(forward);
    if (input.isHeld(buttons::r2)) {
        speed += power * frameSeconds();
    }
    if (input.isHeld(buttons::l2)) {
        speed -= power * frameSeconds();
    }
    Vec3 velocity = forward * speed;
    velocity.z = (height - vehicle.position().z) * follow;
    vehicle.setVelocity(velocity);

    const auto stick = static_cast<float>(input.leftStick.x);
    const bool isTurning = stick > deadZone || stick < -deadZone;
    const float turn = isTurning ? stick / stickMost * turnSpeed : 0.0F;
    vehicle.setSpin(-nose.z, vehicle.right().z, -turn);
}

/* Keeps the height it had when it started, or floats on top of water. Returns false for a normal drive. */
bool driveWithoutGround(const Vehicle &vehicle) {
    constexpr float waterReach = 1.2F;  /* above the water: higher is on a bridge or in the air */
    constexpr float floatHeight = 0.6F; /* of the middle of the vehicle */
    static Vehicle inAir;
    static float startHeight;
    const Vec3 position = vehicle.position();
    if (airDrive) {
        if (vehicle != inAir) {
            startHeight = position.z;
            inAir = vehicle;
        }
        driveAt(vehicle, startHeight + static_cast<float>(lift));
        return true;
    }
    inAir = {};
    float water = 0.0F;
    if (waterDrive && surfaceBelow(position, water) && position.z < water + waterReach) {
        driveAt(vehicle, water + floatHeight);
        return true;
    }
    return false;
}

void changeJump(const Vehicle &vehicle) {
    constexpr float slowHeight = 2.5F; /* metres */
    if (slowJumps && vehicle.height() > slowHeight) {
        World::slowDown(0.5F);
    }
    if (stickToGround) {
        pushDown(vehicle);
    }
    if (gravityChoice != 0 && vehicle.height() > onGround) {
        vehicle.push(up, (1.0F - gravities[gravityChoice]) * gravity * frameSeconds());
    }
}

void updateDiving() {
    const Player player = Player::current();
    const Vehicle vehicle = seaFloorDrive ? player.vehicle() : Vehicle();
    const VehicleInfo *info = infoOf(static_cast<VehicleModel>(vehicle.model()));
    diving.update(player, info && info->kind == VehicleKind::Boat ? Vehicle() : vehicle);
}

void drive() {
    constexpr float jumpSpeed = 8.0F; /* metres per second */
    const bool isAnyOn = nitro || endlessNitro || jump || flying || throttleSpeed != 0 || stickToGround ||
                         gravityChoice != 0 || slowJumps || airDrive || waterDrive;
    if (!isAnyOn) {
        return;
    }
    const Vehicle vehicle = Player::current().vehicle();
    if (!vehicle) {
        return;
    }
    if (nitro || endlessNitro) {
        useNitro(vehicle);
    }
    if (endlessNitro && areKnown(nitrousNeeds)) {
        refillNitrous(vehicle);
    }
    if (jump && padInput().isPressed(buttons::l3) && vehicle.height() < onGround) {
        vehicle.push(up, jumpSpeed);
    }
    if (throttleSpeed != 0) {
        helpThrottle(vehicle);
    }
    if (flying && padInput().isHeld(buttons::r1)) {
        fly(vehicle);
    } else if (!driveWithoutGround(vehicle)) {
        changeJump(vehicle);
    }
}

void frame() {
    speedometer::draw();
    crowd::update();
    updateDiving();
    drive();
}

constexpr IntRange flyingRange = {.min = 50, .max = 500, .step = 25, .initial = 200};
constexpr IntRange throttleRange = {.min = 0, .max = 2000, .step = 50, .initial = 0};
constexpr IntRange liftRange = {.min = 0, .max = 50, .step = 1, .initial = 3};

const Setting settings[] = {
    {"nitro", nitro, false},
    {"endless_nitro", endlessNitro, false},
    {"vehicle_jump", jump, false},
    {"flying_car", flying, false},
    {"flying_speed", flyingSpeed, flyingRange},
    {"throttle_boost", throttleSpeed, throttleRange},
    {"stick_to_ground", stickToGround, false},
    {"vehicle_gravity", gravityChoice, gravityNames, 0},
    {"lift_car", lift, liftRange},
    {"slow_jumps", slowJumps, false},
    {"drive_on_water", waterDrive, false},
    {"drive_under_water", seaFloorDrive, false},
    {"speedometer", speedometer::unit, speedometer::unitNames, 0},
    {"speedometer_place", speedometer::place, speedometer::placeNames, 0},
    {"speedometer_height", speedometer::height, speedometer::heights},
};

constexpr const OffsetId *speedNeeds = needs<Entity::velocityNeeds>;

constexpr Item speedItems[] = {
    Toggle("无速度限制", noSpeedCap)
        .foundBy("cap")
        .needs(needs<handlingNeeds>)
        .about("如果动力充足，可超过游戏允许的 540 公里/小时（335 英里/小时）"),
    Number("加速上限", throttleSpeed, throttleRange, " km/h")
        .shows(lowestIs<"Off">)
        .needs(speedNeeds)
        .about("按住 R2 可以比单独使用发动机更快，直到这个速度"),
};

constexpr Item stickToGroundItems[] = {
    Toggle("贴地", stickToGround)
        .needs(speedNeeds)
        .about("当载具离开道路时将其向下推"),
};

constexpr Item boostItems[] = {
    Toggle("氮气", nitro).needs(speedNeeds).about("L3 发射 4 秒； 12点后又满了"),
    Toggle("无限氮气", endlessNitro)
        .needs(speedNeeds)
        .about("按住 L3 只要你愿意；载具自身的氮气也保持满状态"),
    Action("立即加速", boost).needs(speedNeeds).about("向前一推"),
    Toggle("跳跃", jump).needs(speedNeeds).about("当轮子在地面上时按 L3"),
    Toggle("飞行载具", flying).foundBy("car").needs(speedNeeds).about("按住R1即可飞到视角所看到的地方"),
    Number("飞行极速", flyingSpeed, flyingRange, " km/h")
        .partOf(flying)
        .needs(speedNeeds)
        .about("它飞得多快"),
    Toggle("空中驾驶", airDrive)
        .needs(needs<Entity::velocityNeeds, natives::entitySpin>)
        .about("载具保持在其高度； R2和L2驱动，左摇杆转动"),
    Number("空中高度", lift, liftRange, " m")
        .partOf(airDrive)
        .about("离你出发的地方有多远"),
    Toggle("水面行驶", waterDrive)
        .needs(needs<Entity::velocityNeeds, natives::entitySpin, natives::surfaceHeight>)
        .about("载具漂浮； R2和L2驱动，左摇杆转动"),
    Toggle("水下行驶", seaFloorDrive)
        .needs(needs<divingNeeds>)
        .about("载具在底部行驶，空气不会耗尽"),
    Choice("载具重力", gravityChoice, gravityNames)
        .foundBy("car")
        .needs(speedNeeds)
        .about("当你的载具在空中时下降的速度有多快"),
    Toggle("慢动作跳跃", slowJumps)
        .needs(needs<World::slowMotionNeeds, natives::entityHeight>)
        .about("当你的载具在空中时减慢游戏速度"),
};

constexpr Item speedometerItems[] = {
    Choice("速度表", speedometer::unit, speedometer::unitNames)
        .needs(needs<natives::entityVelocity>)
        .about("在屏幕上显示您的驾驶速度"),
    Choice("速度表位置", speedometer::place, speedometer::placeNames)
        .partOf([] { return speedometer::unit != 0; })
        .about("它位于屏幕上的哪个位置"),
    Number("速度表高度", speedometer::height, speedometer::heights)
        .partOf([] { return speedometer::unit != 0; })
        .about("从那里向上或向下移动"),
};

constexpr Item crowdItems[] = {
    Toggle("穿过载具", crowd::noContact)
        .foundBy("no contact collision cars")
        .needs(needs<noContactNeeds>)
        .about("你不会撞到其他载具，而是穿过它们"),
    Toggle("磁铁", crowd::magnet).needs(needs<crowdNeeds>).about("50m以内的载具来找你"),
    Toggle("弹球", crowd::pinball).needs(needs<crowdNeeds>).about("当您开车时，您附近的载具会弹开"),
};

} // namespace

const Feature drivingFeature = {.settings = settings, .init = crowd::reset, .frame = frame};

const Rows speedRows = speedItems;
const Rows stickToGroundRows = stickToGroundItems;
const Rows boostRows = boostItems;
const Rows speedometerRows = speedometerItems;
const Rows crowdRows = crowdItems;
