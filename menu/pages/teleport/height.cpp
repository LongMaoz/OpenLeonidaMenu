#include "teleport/teleport.hpp"

using namespace ol;

namespace {

int32_t distance;
int32_t altitude;

void goForward() {
    const Player player = Player::current();
    const Vehicle vehicle = player.vehicle();
    const Entity moved = vehicle ? Entity(vehicle) : Entity(player);
    Vec3 step = moved.forward() * static_cast<float>(distance);
    step.z = 0.0F;
    Player::teleport(moved.position() + step);
}

void goUpTo(float height) {
    Vec3 position = Player::current().position();
    if (position.z < height) {
        position.z = height;
    }
    Player::teleport(position);
}

constexpr IntRange distanceRange = {.min = 5, .max = 500, .step = 5, .initial = 10};
constexpr IntRange altitudeRange = {.min = 200, .max = 3000, .step = 100, .initial = 500};

constexpr Setting settings[] = {
    {"teleport_distance", distance, distanceRange},
    {"teleport_altitude", altitude, altitudeRange},
};

constexpr Item items[] = {
    Action("向前传送", goForward)
        .needs(needs<Player::teleportNeeds>)
        .about("也可以穿过墙壁，在你所在的高度"),
    Number("向前距离", distance, distanceRange, " m").about("用于向前传送"),
    Action("向上传送", [] { goUpTo(static_cast<float>(altitude)); })
        .needs(needs<Player::teleportNeeds>)
        .about("你又摔倒了，所以有降落伞或者飞机"),
    Number("向上高度", altitude, altitudeRange, " m").about("对于向上传送：海拔高度"),
    Action("传送到太空", [] { goUpTo(4000.0F); })
        .needs(needs<Player::teleportNeeds>)
        .about("4公里向上；你又摔倒了，所以有降落伞或者飞机"),
};

} // namespace

const Feature heightFeature = {.settings = settings};

const Page heightPage = {.title = "向前与向上", .items = items};
