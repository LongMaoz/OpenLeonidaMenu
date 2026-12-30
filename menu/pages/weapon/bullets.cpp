#include "weapon/weapon.hpp"

#include "common/bullet.hpp"
#include "common/fight.hpp"
#include "weapon/carried.hpp"
#include "weapon/flamethrower.hpp"
#include "weapon/quiet_explosions.hpp"
#include "weapon/special_bullets.hpp"

using namespace ol;

namespace {

constexpr float reach = 300.0F; /* metres */

int32_t explosive; /* 0 is off */
int32_t size;
bool oneShot;
bool fire;
bool pushing;
bool rapid;

float blastSize() {
    return static_cast<float>(size + 1);
}

/* A blast right in front of the player would kill them. */
bool isFar(const Vec3 &position) {
    constexpr float leastDistance = 7.0F;
    return Player::current().distanceTo(position) > leastDistance * blastSize();
}

/* More bullets than the gun shoots by itself. */
void shootRapidly() {
    constexpr uint32_t framesBetween = 3;
    constexpr int32_t damage = 40;
    const Input &input = padInput();
    const Player player = Player::current();
    if (frameNumber() % framesBetween != 0 || !input.isHeld(buttons::r2) || !input.isHeld(buttons::l2) ||
        player.vehicle()) {
        return;
    }
    RayEnd end;
    const Weapon weapon = player.inventory().currentWeapon();
    if (isGun(weapon) && cameraRay(reach, end)) {
        fireBullet(muzzle(), end.position, weapon, damage);
    }
}

void hitEntity(const Entity &entity) {
    constexpr float pushSpeed = 25.0F;
    if (pushing) {
        entity.push(cameraForward(), pushSpeed);
    }
    if (oneShot) {
        killEntity(entity);
    }
}

void frame() {
    if (rapid) {
        shootRapidly();
    }
    const bool isOn = explosive != 0 || oneShot || fire || pushing;
    RayEnd end;
    if (!isOn || !isPlayerShooting() || !cameraRay(reach, end) || !end.hit) {
        return;
    }
    if (isFar(end.position)) {
        if (explosive != 0) {
            explodeAt(end.position, chosenExplosion(explosive), blastSize());
        }
        if (fire) {
            explodeAt(end.position, ExplosionKind::Molotov, 1.0F);
        }
    }
    if (end.entity) {
        hitEntity(end.entity);
    }
}

constexpr const char *sizeNames[] = {"x1", "x2", "x3", nullptr};

const Setting settings[] = {
    {"explosive_bullets", explosive, explosionNames, 0},
    {"explosion_size", size, sizeNames, 0},
    {"one_shot_kill", oneShot, false},
    {"rapid_fire", rapid, false},
    {"fire_ammo", fire, false},
    {"push_bullets", pushing, false},
};

constexpr Item bulletItems[] = {
    Toggle("一枪毙命", oneShot)
        .needs(needs<shotNeeds, natives::entitySetHealth, natives::vehicleExplode>)
        .about("你开枪打死的人，载具爆炸"),
    Toggle("快速射击", rapid)
        .needs(needs<cameraRayNeeds, bulletNeeds>)
        .about("使用 L2 瞄准并按住 R2 可发射更多子弹"),
    Choice("爆炸弹", explosive, explosionNames)
        .needs(needs<shotNeeds, natives::pedExplosion>)
        .about("你的子弹在击中的地方爆炸，但不会靠近你"),
    Choice("爆炸范围", size, sizeNames)
        .partOf([] { return explosive != 0; })
        .withoutPosition()
        .about("你的射击爆炸有多大"),
    Toggle("火焰弹", fire)
        .foundBy("ammo")
        .needs(needs<shotNeeds, natives::pedExplosion>)
        .about("在你击中的地方起火，但不靠近你"),
    Toggle("力场弹", pushing)
        .needs(needs<shotNeeds, natives::entitySetVelocity>)
        .about("你拍摄的东西会被扔掉"),
    Choice("子弹类型", bulletType, bulletTypeNames)
        .needs(needs<shotNeeds, specialBulletNeeds>)
        .about("你的枪还可以发射火箭弹或眩晕弹；火箭不在 10 m 范围内"),
    Toggle("追踪火箭", guidedRockets)
        .needs(needs<guidedRocketNeeds>)
        .about("转动视角来控制火箭飞行"),
    Toggle("喷火器", flamethrower)
        .needs(needs<flamethrowerNeeds>)
        .about("按住R2：火从你的手中发出，最远12 m；也没有枪，只能步行"),
};

constexpr Item quietExplosionItems[] = {
    Toggle("关闭爆炸特效", noExplosionEffects)
        .needs(needs<explosionNeeds>)
        .about("爆炸没有起火或冒烟，但仍然造成损害"),
    Toggle("关闭爆炸镜头抖动", noExplosionShake)
        .needs(needs<explosionNeeds>)
        .about("当物体爆炸时图片保持静止"),
};

} // namespace

const Feature bulletsFeature = {.settings = settings, .frame = frame};

const Rows bulletRows = bulletItems;
const Rows quietExplosionRows = quietExplosionItems;
