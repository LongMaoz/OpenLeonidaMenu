#include "tree/tree.hpp"

#include "weapon/weapon.hpp"

using namespace ol;

namespace {

constexpr Part aimParts[] = {
    steadyAimRows,
    aimModeRows,
    crosshairRows,
    invisibleWeaponRows,
};
Page aimPage = {.title = "瞄准与准星"};

constexpr Part bulletsParts[] = {
    bulletRows, moreBulletRows, Section("效果"), impactRows, quietExplosionRows,
};
Page bulletsPage = {.title = "子弹与伤害"};

constexpr Part funGunsParts[] = {
    gunModeRows,
    shootThingsRows,
    Section("重力枪"),
    gravityGunRows,
};
Page funGunsPage = {.title = "趣味武器"};

constexpr Part punchesParts[] = {
    punchRows,
};
Page punchesPage = {.title = "拳击"};

constexpr Part weaponsParts[] = {
    ammoRows,
    Submenu("获取武器", givePage).about("游戏中的每种武器，按种类分类"),
    Submenu("改装武器", editorPage)
        .icon(icons::gunSwap)
        .about("您手中的枪的附件、颜色和饰面"),
    Submenu("我的武器", inventoryPage).about("你携带的物品，以及可随时恢复的配置"),
    Submenu("自瞄", aimbotPage).about("枪自己瞄准"),
    Submenu("瞄准与准星", aimPage).about("无后坐力、激光、扳机机器人和其他准星"),
    Submenu("子弹与伤害", bulletsPage).about("你的击球会生成什么效果，以及击球的力度有多大"),
    Submenu("趣味武器", funGunsPage).about("拍摄载具、人物、物体或您自己"),
    Submenu("拳击", punchesPage).about("更坚硬、具有爆炸性或致命"),
    Section("无限制"),
    noLimitRows,
};

} // namespace

Page weaponsTree = {.title = "武器"};

namespace {

constexpr ArrangedPage pages[] = {
    {aimPage, aimParts},         {bulletsPage, bulletsParts}, {funGunsPage, funGunsParts},
    {punchesPage, punchesParts}, {weaponsTree, weaponsParts},
};

} // namespace

const ArrangedPages weaponsPages = pages;
