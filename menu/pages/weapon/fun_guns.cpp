#include "weapon/weapon.hpp"

#include "weapon/no_limits.hpp"

using namespace ol;

namespace {

bool teleportGun;
bool gravityGun;
bool canPull;
int32_t launchPower;
int32_t grabReach;

void teleport() {
    constexpr float reach = 300.0F; /* metres */
    constexpr Vec3 above = {.z = 1.0F};
    RayEnd end;
    if (isPlayerShooting() && !Player::isTeleporting() && cameraRay(reach, end) && end.hit) {
        Player::teleport(end.position + above);
    }
}

/* Holds something in front of the player, and throws it. */
class GravityGun {
  public:
    [[nodiscard]] bool isHolding() const { return static_cast<bool>(grabbed_.handle()); }

    void update() {
        if (!gravityGun || !padInput().isHeld(buttons::r2)) {
            letGo();
        } else if (grabbed_) {
            hold();
        } else {
            grab();
        }
    }

  private:
    static constexpr float firstDistance = 8.0F; /* metres */
    static constexpr float leastDistance = 4.0F;

    void grab() {
        RayEnd end;
        if (!Player::current().vehicle() && cameraRay(static_cast<float>(grabReach), end) && end.entity) {
            grabbed_ = end.entity;
            distance_ = firstDistance;
        }
    }

    void hold() {
        constexpr float pullSpeed = 12.0F;  /* metres per second */
        constexpr float followSpeed = 6.0F; /* for each metre it is off */
        const float step = pullSpeed * frameSeconds();
        if (canPull && padInput().isHeld(buttons::l1)) {
            distance_ = distance_ > leastDistance ? distance_ - step : leastDistance;
        } else if (canPull && padInput().isHeld(buttons::r1)) {
            distance_ += step;
        }
        const Vec3 place = cameraPosition() + (cameraForward() * distance_);
        grabbed_.setVelocity((place - grabbed_.position()) * followSpeed);
    }

    void letGo() {
        constexpr float speedStep = 5.0F;
        if (grabbed_) {
            grabbed_.push(cameraForward(), static_cast<float>(launchPower) * speedStep);
        }
        grabbed_ = {};
    }

    Entity grabbed_;
    float distance_ = 0.0F;
};

GravityGun gun;

void frame() {
    if (teleportGun) {
        teleport();
    }
    if (gravityGun || gun.isHolding()) {
        gun.update();
    }
}

constexpr IntRange powerRange = {.min = 1, .max = 20, .step = 1, .initial = 6};
constexpr IntRange reachRange = {.min = 20, .max = 300, .step = 10, .initial = 100};

constexpr Setting settings[] = {
    {"teleport_gun", teleportGun, false},  {"gravity_gun", gravityGun, false},
    {"gravity_gun_pull", canPull, true},   {"launch_power", launchPower, powerRange},
    {"grab_reach", grabReach, reachRange},
};

constexpr const OffsetId *punchNeeds =
    needs<menu::natives::pedCanRagdoll, nearbyNeeds, menu::natives::pedMeleeTarget, natives::entitySetVelocity>;

constexpr Item noLimitItems[] = {
    Toggle("任意射击", shootAnywhere)
        .needs(needs<shootAnywhereNeeds>)
        .about("允许您在游戏禁止的地方使用武器"),
    Toggle("伤害受保护的人", hurtProtected)
        .needs(needs<hurtProtectedNeeds>)
        .about("还会伤害游戏保护的人和载具；首先瞄准他们"),
};

constexpr Item shootThingsItems[] = {
    Toggle("传送枪", teleportGun)
        .needs(needs<shotNeeds, Player::teleportNeeds>)
        .about("带你到拍摄地点"),
    Toggle("抛掷载具", shootVehicles)
        .foundBy("shoot cars")
        .needs(needs<shotNeeds, vehicleNeeds>)
        .about("每次射击还会抛出一辆随机载具"),
    Choice("抛掷人物或动物", shootPeople, shootPeopleNames)
        .foundBy("shoot peds")
        .needs(needs<shotNeeds, personNeeds>)
        .about("每一次射击也会抛出其中一个"),
};

constexpr Item gravityGunItems[] = {
    Toggle("重力枪", gravityGun)
        .needs(needs<cameraRayNeeds, natives::entitySetVelocity, addresses::entityObject>)
        .about("按住R2可以举起你看到的东西，松开则可以扔掉它；只能步行"),
    Number("发射力度", launchPower, powerRange).partOf(gravityGun).about("重力枪投掷的力度有多大"),
    Number("抓取距离", grabReach, reachRange, " m")
        .partOf(gravityGun)
        .about("重力枪能抓取多远的东西"),
    Toggle("拉近或推开", canPull)
        .partOf(gravityGun)
        .about("L1 使你用重力枪握住的东西更近，R1 将其移开"),
};

constexpr Item punchItems[] = {
    Toggle("超级拳", superPunch).needs(punchNeeds).about("你的拳头让人和车飞起来"),
    Number("拳击力度", punchPower, punchRange)
        .partOf([] { return superPunch || explosivePunch; })
        .about("超级拳和爆炸拳扔多远"),
    Toggle("爆炸拳", explosivePunch).needs(punchNeeds).about("你打出的东西会飞走然后爆炸"),
    Toggle("一击必杀", deadlyPunch).needs(punchNeeds).about("没枪打到谁就死"),
};

} // namespace

const Feature funGunsFeature = {.settings = settings, .frame = frame};

const Rows noLimitRows = noLimitItems;
const Rows shootThingsRows = shootThingsItems;
const Rows gravityGunRows = gravityGunItems;
const Rows punchRows = punchItems;
