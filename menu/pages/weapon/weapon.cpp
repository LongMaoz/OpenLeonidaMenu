#include "weapon/weapon.hpp"

#include "weapon/crosshair.hpp"

using namespace ol;

namespace {

bool infiniteAmmo;
bool noReload;

/* How many guns fit, small ones and large ones. */
void applyCarryAll(const Entity &entity, bool on) {
    constexpr uint32_t many = 64;
    static uint32_t normal[2];
    const InventoryData *all = entity.asPerson().inventory().data();
    if (!all) {
        return;
    }
    uintptr_t limit = reinterpret_cast<uintptr_t>(all) + menu::values::carryLimits.get();
    for (uint32_t &own : normal) {
        const auto now = memory::read<uint32_t>(limit);
        if (on && now != many) {
            own = now;
            memory::write<uint32_t>(limit, many);
        } else if (!on && own != 0) {
            memory::write<uint32_t>(limit, own);
        }
        limit += sizeof(uint32_t);
    }
}

EntitySwitch switches[] = {
    {infiniteAmmo, [](const Entity &player, bool on) { menu::natives::pedInfiniteAmmo.call(player, on); }},
    {noReload, [](const Entity &player, bool on) { menu::natives::pedInfiniteClip.call(player, on); }},
    {carryAllGuns, applyCarryAll},
};

void frame() {
    const Player player = Player::current();
    for (EntitySwitch &each : switches) {
        each.update(player);
    }
}

const Setting settings[] = {
    {"infinite_ammo", infiniteAmmo, false},
    {"no_reload", noReload, false},
    {"carry_every_gun", carryAllGuns, false},
};

constexpr Item ammoItems[] = {
    Toggle("无限弹药", infiniteAmmo)
        .needs(needs<menu::natives::pedInfiniteAmmo>)
        .about("你的弹药永远不会减少，但你仍然需要重新装弹"),
    Toggle("无需换弹", noReload).needs(needs<menu::natives::pedInfiniteClip>).about("杂志永远不会空"),
    Action("弹药上限", fillHeldGun)
        .needs(needs<ammoNeeds>)
        .about("填满手中武器的弹药和弹匣"),
    Action("补满弹匣", refillClip)
        .foundBy("clip ammo")
        .needs(needs<ammoNeeds>)
        .about("在不使用弹药的情况下将枪装在手中"),
};

constexpr Item crosshairItems[] = {
    Choice("准星样式", crosshair, crosshairNames)
        .needs(needs<crosshairNeeds>)
        .about("为了你手中的武器；游戏本身回归正常"),
};

} // namespace

bool isPlayerShooting() {
    return (menu::natives::pedShooting.call<uint32_t>(Player::current()) & 1U) != 0;
}

Vec3 muzzle() {
    constexpr Vec3 shoulder = {.z = 0.5F}; /* above the middle of the player */
    return Player::current().position() + cameraForward().horizontal() + shoulder;
}

const Feature weaponFeature = {.settings = settings, .frame = frame};

const Rows ammoRows = ammoItems;
const Rows crosshairRows = crosshairItems;
