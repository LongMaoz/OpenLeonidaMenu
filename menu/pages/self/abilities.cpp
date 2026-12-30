#include "self/self.hpp"

#include "particles/particles.hpp"

using namespace ol;

namespace {

bool positionFrozen;
int32_t swimSpeed;
bool seatbelt;
int32_t explosion;
int32_t aura;
int32_t auraRange;

constexpr const char *swimNames[] = {"关闭", "x2", "x3", "x4", nullptr};

/* --- Light ----------------------------------------------------------------------------------- */

struct Color {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

constexpr const char *auraNames[] = {
    "关闭", "白色", "红色", "绿色", "蓝色", "紫色", "彩虹", "警察", "闪烁", nullptr,
};
constexpr Color auraColors[] = {
    {.red = 255, .green = 255, .blue = 255}, {.red = 255, .green = 40, .blue = 40},
    {.red = 40, .green = 255, .blue = 40},   {.red = 60, .green = 90, .blue = 255},
    {.red = 180, .green = 60, .blue = 255},
};
constexpr int32_t rainbowAura = 6;
constexpr int32_t policeAura = 7;
constexpr int32_t flickeringAura = 8;

/* One of the colours while the light goes around red, green and blue. */
uint8_t rainbow(uint32_t shift) {
    constexpr uint32_t speed = 4;
    constexpr uint32_t shades = 256;
    const uint32_t at = ((frameNumber() * speed) + (shift * shades)) % (3 * shades);
    if (at >= 2 * shades) {
        return 0;
    }
    return static_cast<uint8_t>(at < shades ? at : (2 * shades) - 1 - at);
}

Color auraColor() {
    constexpr uint32_t blinkFrames = 12;
    if (aura == rainbowAura) {
        return {.red = rainbow(0), .green = rainbow(1), .blue = rainbow(2)};
    }
    if (aura == policeAura) {
        constexpr Color red = {.red = 255, .green = 0, .blue = 0};
        constexpr Color blue = {.red = 0, .green = 0, .blue = 255};
        return (frameNumber() / blinkFrames) % 2 == 0 ? red : blue;
    }
    if (aura == flickeringAura) {
        return auraColors[0];
    }
    return auraColors[aura - 1];
}

/* Like a lamp with a bad contact: it stays on or off for a moment, never for the same time. */
bool isFlickeredOff() {
    constexpr uint32_t shortest = 6; /* frames */
    constexpr int32_t longer = 18;
    static bool isOff;
    static uint32_t changesAt;
    if (frameNumber() >= changesAt) {
        isOff = !isOff;
        changesAt = frameNumber() + shortest + static_cast<uint32_t>(randomBelow(longer));
    }
    return isOff;
}

void shine(const Player &player) {
    constexpr float strength = 4.0F;
    if (aura == flickeringAura && isFlickeredOff()) {
        return;
    }
    const Color color = auraColor();
    menu::natives::light.call(player.position(), color.red, color.green, color.blue, static_cast<float>(auraRange),
                              strength);
}

/* --- The player ------------------------------------------------------------------------------ */

/* A frozen player can still walk, so this puts them back. */
void holdInPlace(const Player &player) {
    static Vec3 place;
    static Player held;
    if (!positionFrozen || !player || player.vehicle()) {
        held = {};
        return;
    }
    if (player != held) {
        held = player;
        place = player.position();
    }
    player.setPosition(place);
}

/* Keeps the player in the seat in a crash. */
void applySeatbelt(const Entity &player, bool on) {
    constexpr int32_t seatbeltFlag = 3;
    natives::pedKeepSeat.call(player, on);
    natives::pedSetFlag.call(player, seatbeltFlag, on);
}

EntitySwitch switches[] = {
    {positionFrozen, [](const Entity &player, bool on) { player.setFrozen(on); }},
    {seatbelt, applySeatbelt},
};

void swimFaster(const Player &player) {
    if (menu::natives::pedSwimming.call<bool>(player)) {
        player.moveBy(player.velocity() * (static_cast<float>(swimSpeed) * frameSeconds()));
    }
}

void frame() {
    const Player player = Player::current();
    holdInPlace(player);
    for (EntitySwitch &each : switches) {
        each.update(player);
    }
    if (!player) {
        return;
    }
    if (aura != 0) {
        shine(player);
    }
    if (swimSpeed != 0) {
        swimFaster(player);
    }
}

void fallOver() {
    constexpr Vec3 below = {.z = 0.5F};
    const Player player = Player::current();
    if (player.vehicle()) {
        showProblem("Get out of the vehicle first.");
    } else {
        knockOverAt(player.position() - below);
    }
}

void explode() {
    if (explosion != 0) {
        explodeAt(Player::current().position(), chosenExplosion(explosion), 1.0F);
    }
}

constexpr IntRange auraRanges = {.min = 1, .max = 30, .step = 1, .initial = 8};

constexpr Setting settings[] = {
    {"light_aura", aura, auraNames, 0},
    {"light_aura_range", auraRange, auraRanges},
    {"seatbelt", seatbelt, false},
    {"swim_speed", swimSpeed, swimNames, 0},
};

constexpr Item seatbeltItems[] = {
    Toggle("安全带", seatbelt)
        .needs(needs<natives::pedKeepSeat, natives::pedSetFlag>)
        .about("发生车祸时您留在座位上"),
};

constexpr Item swimFallItems[] = {
    Choice("快速游泳", swimSpeed, swimNames)
        .withoutPosition()
        .needs(needs<Entity::moveNeeds, menu::natives::pedSwimming>)
        .about("你游得快多少"),
    Action("跌倒", fallOver)
        .foundBy("ragdoll")
        .needs(needs<natives::explosion>)
        .about("你的性格会暂时变得无力；只能步行"),
    Toggle("冻结位置", positionFrozen)
        .needs(needs<natives::entityFreeze, natives::entityMove>)
        .about("你呆在原地，没有什么能让你感动；不在车内"),
};

constexpr Item flyItems[] = {
    Toggle("超人", superman)
        .needs(needs<Entity::moveNeeds, natives::entityFreeze>)
        .about("飞到你看到的地方：左摇杆，R1向上，L1向下，L3快速；墙壁和地面阻止你"),
    Toggle("喷气背包", jetpack)
        .needs(needs<Entity::moveNeeds, natives::entityFreeze, natives::entityHeight, particleNeeds>)
        .about("按住R1向上，L1向下；左摇杆转向，L3 快"),
};

constexpr Item powerItems[] = {
    Toggle("浩克", hulk)
        .foundBy("god jump punch")
        .needs(needs<Entity::invincibleNeeds, Entity::moveNeeds, menu::natives::pedJumping,
                     menu::natives::pedMeleeTarget, natives::entityHeight>)
        .about("没有什么会伤害你，你跳得又高又远，你的拳头会扔人和载具"),
    Toggle("恶灵骑士", ghostRider)
        .needs(needs<particleNeeds>)
        .about("您和您的载具上有火焰；他们什么也不烧"),
    Choice("光环", aura, auraNames).needs(needs<menu::natives::light>).about("与你一起移动的光"),
    Number("光环范围", auraRange, auraRanges, " m")
        .partOf([] { return aura != 0; })
        .needs(needs<menu::natives::light>)
        .about("光能到达多远"),
};

constexpr Item explodeMyselfItems[] = {
    Choice("引爆自己", explosion, explosionNames)
        .onConfirm(explode)
        .needs(needs<natives::pedExplosion>)
        .about("×键在你站的地方爆炸；他们中的大多数会杀了你"),
};

} // namespace

bool hulk;

const Feature abilitiesFeature = {.settings = settings, .frame = frame};

const Rows seatbeltRows = seatbeltItems;
const Rows swimFallRows = swimFallItems;
const Rows flyRows = flyItems;
const Rows powerRows = powerItems;
const Rows explodeMyselfRows = explodeMyselfItems;
