#include "ol/explosion.hpp"

#include "ol/player.hpp"

namespace ol {

namespace {

constexpr float ownShake = -1.0F; /* what the kind shakes the camera by itself */

/* The kinds of the names below. */
constexpr uint8_t kinds[] = {
    0,  0,  1,  2,  3,  4,  5,  6,  7,  17, 39, 45, 56, 11, 38, 22, 25, 26, 33, 21, 15, 24, 13, 14, 8,  9,  10, 16, 20,
    53, 54, 64, 55, 40, 43, 42, 44, 27, 31, 41, 58, 35, 61, 50, 51, 28, 52, 66, 65, 18, 32, 37, 59, 46, 47, 48, 49, 62,
};

void explode(const Vec3 &position, int32_t kind, float damage, bool shown) {
    const bool sound = shown;
    const bool invisible = !shown;
    natives::explosion.call(position, kind, 0, damage, sound, invisible, shown ? ownShake : 0.0F);
}

} // namespace

const char *const explosionNames[] = {
    "Off",
    "手榴弹",
    "粘性炸弹",
    "莫洛托夫",
    "大火",
    "高辛烷",
    "车",
    "Plane",
    "汽油泵",
    "Train",
    "油船",
    "Truck",
    "Helicopter",
    "Boat",
    "火箭",
    "鱼雷",
    "炸药",
    "炸药堆",
    "Lightning",
    "Firework",
    "煤气罐",
    "灯笼",
    "Smoke",
    "催泪瓦斯",
    "Steam",
    "火焰喷射",
    "水射流",
    "灭火器",
    "鸟粪",
    "Flashbang",
    "近距离地雷",
    "坦尼莱特",
    "桶",
    "超级爆炸",
    "大罐",
    "罐",
    "燃料",
    "炸药（挥发性）",
    "炸药箭",
    "违约指控",
    "小缺口",
    "摩托车",
    "电动车",
    "小船",
    "大船",
    "储气罐",
    "鼓风",
    "油容器",
    "充气流行",
    "火焰爆发",
    "磷",
    "Flare",
    "火箭轨迹",
    "泡沫",
    "粉末",
    "喷水",
    "喷漆",
    "消火栓（侧面）",
    nullptr,
};

ExplosionKind chosenExplosion(int32_t choice) {
    return static_cast<ExplosionKind>(kinds[choice]);
}

void explodeAt(const Vec3 &position, ExplosionKind kind, float damage) {
    constexpr bool sound = true;
    constexpr bool invisible = false;
    natives::pedExplosion.call(Player::current(), position, kind, damage, sound, invisible, ownShake);
}

void explodeByNobodyAt(const Vec3 &position, ExplosionKind kind, float damage) {
    explode(position, static_cast<int32_t>(kind), damage, true);
}

void knockOverAt(const Vec3 &position) {
    constexpr int32_t push = 12; /* a kind of explosion that only pushes */
    explode(position, push, 0.02F, false);
}

} // namespace ol
