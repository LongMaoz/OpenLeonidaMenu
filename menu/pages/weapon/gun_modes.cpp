#include "weapon/weapon.hpp"

#include "common/bullet.hpp"
#include "misc/misc.hpp"
#include "weapon/carried.hpp"
#include "weapon/shot_mode.hpp"

using namespace ol;

namespace {

constexpr int32_t damage = 100;

bool airstrike;
bool tenfold;
int32_t mode;
int32_t slowAim;
bool invisible;
bool triggerbot;
bool laser;
int32_t laserColor;
int32_t impact;
bool firework;

ShotMode chosenMode() {
    return static_cast<ShotMode>(mode);
}

/* --- Bullets --------------------------------------------------------------------------------- */

Weapon heldWeapon() {
    return Player::current().inventory().currentWeapon();
}

/* More bullets, a little off to every side. */
void fireMore(const Vec3 &target) {
    constexpr int32_t more = 9;
    constexpr float spread = 0.03F;
    const Weapon weapon = heldWeapon();
    if (!isGun(weapon)) {
        return;
    }
    const Vec3 from = muzzle();
    const float off = from.distance(target) * spread;
    for (int32_t i = 0; i < more; i++) {
        const Vec3 aside = {
            .x = randomBetween(-off, off),
            .y = randomBetween(-off, off),
            .z = randomBetween(-off, off),
        };
        fireBullet(from, target + aside, weapon, damage);
    }
}

/* Some blasts around a place, one after the other. */
class Airstrike {
  public:
    void call(const Vec3 &place) {
        constexpr float leastDistance = 10.0F; /* metres */
        constexpr uint32_t frames = 60;
        if (Player::current().distanceTo(place) > leastDistance) {
            place_ = place;
            framesLeft_ = frames;
        }
    }

    void update() {
        constexpr uint32_t blasts = 4;
        constexpr uint32_t framesBetween = 8;
        constexpr float radius = 4.0F;
        if (framesLeft_ == 0) {
            return;
        }
        framesLeft_--;
        if (framesLeft_ < blasts * framesBetween && framesLeft_ % framesBetween == 0) {
            explodeAt(randomAround(place_, 0.0F, radius), ExplosionKind::Rocket, 1.0F);
        }
    }

  private:
    Vec3 place_;
    uint32_t framesLeft_ = 0;
};

Airstrike strike;

/* --- Aiming ---------------------------------------------------------------------------------- */

constexpr const char *slowNames[] = {"关闭", "瞄准时", "射击时", nullptr};
constexpr int32_t whileAiming = 1;
constexpr int32_t whileShooting = 2;

struct LightColor {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

constexpr const char *laserNames[] = {"红色", "绿色", "蓝色", "白色", "黄色", "粉色", "青色", "橙色", nullptr};
constexpr LightColor laserColors[] = {
    {.red = 255, .green = 0, .blue = 0},   {.red = 0, .green = 255, .blue = 0},
    {.red = 0, .green = 60, .blue = 255},  {.red = 255, .green = 255, .blue = 255},
    {.red = 255, .green = 230, .blue = 0}, {.red = 255, .green = 60, .blue = 200},
    {.red = 0, .green = 255, .blue = 255}, {.red = 255, .green = 120, .blue = 0},
};
static_assert(count(laserNames) == count(laserColors) + 1, "one name for each color");

uint32_t laserSample(const Item & /*item*/) {
    const LightColor &color = laserColors[laserColor];
    return rgb(color.red, color.green, color.blue);
}

void shineLaser(const Vec3 &place) {
    constexpr float before = 0.1F; /* the surface, in metres */
    constexpr float radius = 0.35F;
    constexpr float strength = 60.0F;
    const LightColor &color = laserColors[laserColor];
    menu::natives::light.call(place - (cameraForward() * before), color.red, color.green, color.blue, radius, strength);
}

/* Shoots by itself when the player aims at somebody. */
void pullTrigger(const RayEnd &end) {
    constexpr uint32_t framesBetween = 8;
    static uint32_t last;
    const Weapon weapon = heldWeapon();
    if (frameNumber() - last >= framesBetween && end.entity.asPerson().isAlive() && isGun(weapon)) {
        fireBullet(muzzle(), end.position, weapon, damage);
        last = frameNumber();
    }
}

void whileAimingAt(const RayEnd &end) {
    if (laser && end.hit) {
        shineLaser(end.position);
    }
    if (triggerbot) {
        pullTrigger(end);
    }
    if (chosenMode() == ShotMode::Magnet && end.hit) {
        useMagnet(end.position);
    }
}

/* --- Effects --------------------------------------------------------------------------------- */

/* The names begin with "Off". */
constexpr const char *impactNames[] = {
    "关闭",         "烟花", "闪光弹", "火箭爆炸", "火花", "电击", "余烬",
    "血爆", "玻璃",    "灰尘",      "沙",         "水",  nullptr,
};
constexpr Particle impacts[] = {
    Particle::named("exp_grd_firework", "exp_core"),
    Particle::named("exp_grd_flashbang", "exp_core"),
    Particle::named("exp_air_rpg", "exp_core"),
    Particle::named("ent_sht_sparks", "ent_core"),
    Particle::named("ent_sht_electric_sparks", "ent_core"),
    Particle::named("weap_bul_entry_embers", "weap_core"),
    Particle::named("blood_explosion", "core"),
    Particle::named("glass_smash", "code_core"),
    Particle::named("col_bang_generic_dust", "core"),
    Particle::named("col_bang_sand", "core"),
    Particle::named("water_splash_obj_in", "code_core"),
};
static_assert(count(impactNames) == count(impacts) + 2, "one name for each effect");
constexpr const Particle &fireworkEffect = impacts[0];

void showFirework() {
    constexpr uint32_t rightHand = 0xb35aba83;
    constexpr float scale = 0.3F;
    if (loadParticles(fireworkEffect.file)) {
        burstParticle(fireworkEffect, Player::current(), rightHand, scale);
    }
}

void showImpact(const Vec3 &place) {
    const Particle &effect = impacts[impact - 1];
    if (loadParticles(effect.file)) {
        burstParticleAt(effect, place, 1.0F);
    }
}

/* --- Every frame ----------------------------------------------------------------------------- */

void onShot(const RayEnd &end) {
    if (firework) {
        showFirework();
    }
    if (!end.hit) {
        return;
    }
    if (impact != 0) {
        showImpact(end.position);
    }
    if (tenfold) {
        fireMore(end.position);
    }
    if (airstrike) {
        strike.call(end.position);
    }
    useShotMode(chosenMode(), end);
}

EntitySwitch invisibleWeapon(invisible, [](const Entity &player, bool on) {
    menu::natives::pedWeaponVisible.call(player, !on, 0, 0, 0);
});

void frame() {
    constexpr float reach = 250.0F; /* metres */
    const Player player = Player::current();
    const Input &input = padInput();
    const bool isAiming = input.isHeld(buttons::l2) && !player.vehicle();
    invisibleWeapon.update(player);
    strike.update();
    updateGrapple();
    if (isAiming && (slowAim == whileAiming || (slowAim == whileShooting && input.isHeld(buttons::r2)))) {
        World::slowDown(0.5F);
    }
    const bool isAnyOn =
        airstrike || tenfold || chosenMode() != ShotMode::Off || impact != 0 || firework || laser || triggerbot;
    const bool hasShot = isAnyOn && isPlayerShooting();
    RayEnd end;
    if (!isAnyOn || (!isAiming && !hasShot) || !cameraRay(reach, end)) {
        return;
    }
    if (isAiming) {
        whileAimingAt(end);
    }
    if (hasShot) {
        onShot(end);
    }
}

const Setting settings[] = {
    {"airstrike_gun", airstrike, false},
    {"tenfold_bullets", tenfold, false},
    {"gun_mode", mode, shotModeNames, 0},
    {"magnet_gun_pulls", magnetTarget, magnetTargetNames, 0},
    {"slow_aim", slowAim, slowNames, 0},
    {"aim_night_vision", aimNightVision, false},
    {"invisible_weapon", invisible, false},
    {"triggerbot", triggerbot, false},
    {"aim_snap", aimSnap, false},
    {"laser", laser, false},
    {"laser_color", laserColor, laserNames, 0},
    {"impact_fx", impact, impactNames, 0},
    {"firework_muzzle", firework, false},
};

constexpr Item aimModeItems[] = {
    Choice("慢动作瞄准", slowAim, slowNames)
        .needs(needs<World::slowMotionNeeds>)
        .about("当你用 L2 瞄准时或仅当你射击时减慢游戏速度"),
    Toggle("自动锁敌", aimSnap)
        .needs(needs<aimbotNeeds>)
        .about("按 L2 时将视角暂时转向最近的目标"),
    Toggle("自动扳机", triggerbot)
        .needs(needs<cameraRayNeeds, bulletNeeds>)
        .about("当你用 L2 瞄准某人时会自动射击"),
    Toggle("瞄准时夜视", aimNightVision)
        .needs(needs<effectNeeds>)
        .about("当您用 L2 瞄准时亮起，然后再次熄灭"),
    Toggle("激光瞄准器", laser)
        .needs(needs<cameraRayNeeds, menu::natives::light>)
        .about("L2瞄准的地方有一个小灯"),
    Choice("激光颜色", laserColor, laserNames).partOf(laser).color(laserSample).about("那光的颜色"),
};

constexpr Item invisibleWeaponItems[] = {
    Toggle("隐形武器", invisible)
        .needs(needs<menu::natives::pedWeaponVisible>)
        .about("仅外观：它仍然在拍摄"),
};

constexpr Item moreBulletItems[] = {
    Toggle("十倍子弹", tenfold)
        .needs(needs<shotNeeds, bulletNeeds>)
        .about("每次射击都会在周围发射九颗子弹"),
    Toggle("空袭枪", airstrike)
        .needs(needs<shotNeeds, natives::pedExplosion>)
        .about("如果距离超过 10 m，四枚火箭会落在您射击的地方"),
};

constexpr Item impactItems[] = {
    Choice("命中特效", impact, impactNames)
        .foundBy("impact fx")
        .needs(needs<shotNeeds, particleNeeds, natives::particleStartAt>)
        .about("射击命中的效果；它不会造成任何损害"),
    Toggle("枪口烟花", firework)
        .needs(needs<shotNeeds, particleNeeds>)
        .about("每一次射击都在你的手上绽放烟花"),
};

constexpr Item gunModeItems[] = {
    Choice("武器模式", mode, shotModeNames)
        .needs(needs<shotNeeds, Entity::moveNeeds, addresses::entityObject>)
        .about("你的镜头会做什么；当您使用 L2 瞄准时，磁铁已经开始工作"),
    Choice("磁力吸附", magnetTarget, magnetTargetNames)
        .partOf([] { return mode == static_cast<int32_t>(ShotMode::Magnet); })
        .about("从距离 L2 60 m 到您瞄准的地方会发生什么"),
};

} // namespace

const Feature gunModesFeature = {.settings = settings, .frame = frame};

const Rows aimModeRows = aimModeItems;
const Rows invisibleWeaponRows = invisibleWeaponItems;
const Rows moreBulletRows = moreBulletItems;
const Rows impactRows = impactItems;
const Rows gunModeRows = gunModeItems;
