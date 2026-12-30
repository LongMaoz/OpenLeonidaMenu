#include "stats/bags.hpp"

#include "common/fixed_list.hpp"

using namespace ol;

namespace bags {

namespace {

constexpr uint64_t duffelBag = 0xcc8b2ec5037e818d;

struct Bag {
    Entity prop;
    int32_t cash = 0;
};

FixedList<Bag, 8> dropped;
int32_t nextCash; /* in the bag that still loads */

void appeared(const Entity &prop) {
    if (!prop) {
        showProblem("袋子没有装载。再试一次。");
        return;
    }
    natives::entityKeep.call(prop, true, 0);
    dropped.add({.prop = prop, .cash = nextCash});
}

/* The place of a person is at the hips, and the bag lies on the ground. */
bool isAtFeet(const Vec3 &way) {
    constexpr float reach = 1.5F; /* metres */
    constexpr float highest = 2.0F;
    return way.horizontalLength() < reach && way.z < highest && way.z > -highest;
}

} // namespace

void drop(int32_t cash) {
    constexpr float distance = 3.0F; /* metres */
    constexpr float below = 0.8F;
    if (dropped.isFull()) {
        showProblem("先拿起其他一些袋子。");
        return;
    }
    const Player player = Player::current();
    const Vec3 forward = player.forward().horizontal();
    if (!player.canMoveBy(forward * distance)) {
        showProblem("你面前没有空间。");
        return;
    }
    const Vec3 step = {.x = forward.x * distance, .y = forward.y * distance, .z = -below};
    if (!requestProp({.model = duffelBag, .position = player.position() + step, .forward = forward}, appeared)) {
        showProblem("等待最后一个物体出现。");
        return;
    }
    nextCash = cash;
}

int32_t pickUp() {
    const Vec3 place = Player::current().position();
    for (int32_t i = dropped.size() - 1; i >= 0; i--) {
        const Bag bag = dropped[i];
        if (!bag.prop) {
            dropped.remove(i); /* the game took it away */
        } else if (isAtFeet(bag.prop.position() - place) && bag.prop.remove()) {
            dropped.remove(i);
            return bag.cash;
        }
    }
    return 0;
}

} // namespace bags
