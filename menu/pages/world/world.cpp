#include "world/world.hpp"

#include "common/lowest_is.hpp"
#include "common/picture_change.hpp"
#include "world/density.hpp"

using namespace ol;

namespace {

bool ghostTown;
bool emp;

/* Traffic can drive on without an engine, so this also takes its speed away. */
void cutPower(const Entity &vehicle) {
    constexpr float speedLeft = 0.6F;
    cutEngine(vehicle);
    Vec3 velocity = vehicle.velocity();
    velocity.x *= speedLeft;
    velocity.y *= speedLeft;
    vehicle.setVelocity(velocity);
}

/* Each counts for one frame. */
void keepEmpty() {
    constexpr NativeId densities[] = {
        menu::natives::peopleDensity,
        menu::natives::streetPeopleDensity,
        menu::natives::scenarioDensity,
        menu::natives::trafficDensity,
    };
    for (const NativeId &density : densities) {
        density.call(0.0F);
    }
}

/* --- Blackout -------------------------------------------------------------------------------- */

int32_t blackout;
constexpr const char *blackoutNames[] = {"关闭", "城市", "全部", nullptr};
constexpr int32_t everything = 2;

/* A test of the game that is never shown. Not all of them will do: some are switched off or have a low priority. */
BorrowedChange darkness(0x68ce9624, 7);

PictureChange::Number pictureNumber(uint32_t id, float value) {
    return {.id = id, .value = value, .unknown = 0.0F};
}

/* The far lights of the city have a switch of their own. The game may turn it back, such as when it loads another part
 * of the city. */
void switchFarLights(bool out) {
    constexpr uint32_t framesBetween = 60;
    static bool applied;
    if (out != applied || (out && frameNumber() % framesBetween == 0)) {
        menu::natives::lampsOut.call(out);
        applied = out;
    }
}

constexpr const OffsetId *blackoutNeeds = needs<borrowedChangeNeeds, menu::natives::lampsOut, menu::values::pictureGlow,
                                                menu::values::pictureLamps, menu::values::pictureLights>;

void updateBlackout() {
    if (!areKnown(blackoutNeeds)) {
        return;
    }
    switchFarLights(blackout != 0);
    const auto glow = static_cast<uint32_t>(menu::values::pictureGlow.get());
    if (blackout == 0) {
        darkness.hide(pictureNumber(glow, 1.0F));
        return;
    }
    const auto lamps = static_cast<uint32_t>(menu::values::pictureLamps.get());
    const auto lights = static_cast<uint32_t>(menu::values::pictureLights.get());
    darkness.show({
        pictureNumber(glow, 0.0F),
        pictureNumber(glow + 3, 0.0F),
        pictureNumber(glow + 5, 0.0F),
        pictureNumber(lamps, 0.0F),
        pictureNumber(blackout == everything ? lights : lamps, 0.0F),
    });
}

/* --- People and traffic ---------------------------------------------------------------------- */

void init() {
    darkness.reset();
}

void frame() {
    constexpr uint32_t empFrames = 15;
    constexpr float empRadius = 100.0F; /* metres */
    static bool isEmpty;
    updateBlackout();
    if (ghostTown) {
        keepEmpty();
        if (!isEmpty) {
            clearStreets();
        }
    }
    isEmpty = ghostTown;
    if (emp && frameNumber() % empFrames == 0) {
        eachNear(EntityKind::Vehicle, empRadius, cutPower);
    }
}

constexpr Item densityItems[] = {
    Number("人流量", peoplePercent, peopleRange, "%")
        .shows(percentOfNormal)
        .foundBy("density peds pedestrians")
        .needs(needs<peopleDensityNeeds>)
        .about("100%为正常；更多也会提高游戏对人物的限制，这可能会导致帧数增加"),
    Toggle("拥挤街道", packedStreets)
        .needs(needs<trafficDensityNeeds, fillNeeds>)
        .about("游戏允许的载具数量尽可能多"),
    Toggle("空城", ghostTown)
        .needs(needs<menu::natives::peopleDensity, menu::natives::streetPeopleDensity, menu::natives::scenarioDensity,
                     menu::natives::trafficDensity>)
        .about("带走了所有的人和载具，没有新的来了"),
    Action("立即填满街道", fillStreets).needs(needs<fillNeeds>).about("立即带来新的人员和载具"),
};

constexpr Item blackoutItems[] = {
    Choice("停电", blackout, blackoutNames)
        .needs(blackoutNeeds)
        .about("城市熄灭了城市的灯光，其他一切也都熄灭了"),
    Toggle("关闭附近引擎", emp)
        .foundBy("emp blackout cars")
        .needs(needs<nearbyNeeds, natives::vehicleStartEngine, natives::entitySetVelocity>)
        .about("100 m 内的所有载具中，但不是你的"),
};

} // namespace

void cutEngine(const Entity &vehicle) {
    natives::vehicleStartEngine.call(vehicle, false, true, false);
}

const Feature worldFeature = {.init = init, .frame = frame};

const Rows densityRows = densityItems;
const Rows blackoutRows = blackoutItems;
