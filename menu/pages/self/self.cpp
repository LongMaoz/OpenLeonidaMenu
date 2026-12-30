#include "self/self.hpp"

using namespace ol;

namespace {

bool godMode;
bool isProtected;

EntitySwitch protection(isProtected, [](const Entity &player, bool on) { player.setInvincible(on); });

void frame() {
    isProtected = isPlayerProtected();
    protection.update(Player::current());
}

/* --- Armour ---------------------------------------------------------------------------------- */

Task filling;

/* Puts on the first one that the shops have for the player. */
bool putOnArmour(const Player &player) {
    static ClothesPiece room[1];
    const Clothes clothes = player.clothes();
    const List<ClothesPiece> found = clothesFor(ClothesSlot::BodyArmour, clothes.madeFor(), room);
    return found.size() > 0 && clothes.putOn(found[0]);
}

/* The armour is there some frames after the clothes changed. */
void fillWhenWorn() {
    constexpr int32_t mostTries = 30;
    static int32_t tries;
    tries = 0;
    filling.cancel();
    filling = Scheduler::every({.frames = 10}, [] {
        if (!Clothes::isChanging() && Player::current().refillArmour()) {
            filling.cancel();
        } else if (++tries == mostTries) {
            filling.cancel();
            showProblem("The game did not fill this armour.");
        }
    });
}

void refillArmour() {
    const Player player = Player::current();
    if (player.refillArmour()) {
        return;
    }
    if (putOnArmour(player)) {
        fillWhenWorn();
    } else {
        showProblem("You cannot put on armour now.");
    }
}

constexpr Setting settings[] = {
    {"god_mode", godMode, false},
};

constexpr Item healItems[] = {
    Toggle("上帝模式", godMode).needs(needs<Entity::invincibleNeeds>).about("没有什么可以伤害你"),
    Action("回满生命", [] { Player::current().heal(); }).needs(needs<Person::healthNeeds>).about("充满你的生命值"),
    Action("补满护甲", refillArmour)
        .needs(needs<Person::armourNeeds, Clothes::needs>)
        .about("填充你的防弹衣，如果你没穿的话先穿上一件"),
};

} // namespace

bool isPlayerProtected() {
    return godMode || hulk;
}

const Feature selfFeature = {.settings = settings, .frame = frame};

const Rows healRows = healItems;
