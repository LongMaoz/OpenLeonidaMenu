#include "self/condition.hpp"
#include "stats/fitness.hpp"

using namespace ol;

/* The game knows when Jason and Lucia last ate and slept. Hunger slows down how health comes back, and tiredness does
 * the same to stamina. */

namespace {

constexpr int32_t full = 100;

int32_t food = full; /* percent, of the one who is played */
int32_t rest = full;
bool neverHungry;
bool neverTired;
bool isShown;

uint32_t colorOf(int32_t percent) {
    constexpr uint32_t good = 0xE6E6E6;
    constexpr uint32_t low = 0xFFC83C;
    constexpr uint32_t empty = 0xFF4B4B;
    if (percent >= 30) {
        return good;
    }
    return percent >= 10 ? low : empty;
}

void show() {
    /* To the right of the minimap, above the frame rate and the temperatures. */
    constexpr TextBox box = {.x = 688.0F, .y = 1545.0F, .width = 700.0F, .height = 60.0F};
    constexpr uint32_t gray = 0xD2D2D2;
    constexpr int32_t small = 26;
    constexpr int32_t large = 36;
    char foodText[8];
    char restText[8];
    TextWriter(foodText).append(food).append("%");
    TextWriter(restText).append(rest).append("%");
    const TextSpan spans[] = {
        {.text = "Food  ", .size = small, .color = gray},
        {.text = foodText, .size = large, .color = colorOf(food)},
        {.text = "    Rest  ", .size = small, .color = gray},
        {.text = restText, .size = large, .color = colorOf(rest)},
    };
    showOverlayText(box, spans);
}

void keepFull() {
    constexpr uint32_t framesBetween = 30;
    if (frameNumber() % framesBetween != 0) {
        return;
    }
    for (const Character who : allCharacters) {
        const Fitness fitness = Fitness::of(who);
        if (neverHungry) {
            fitness.setFood(full);
        }
        if (neverTired) {
            fitness.setRest(full);
        }
    }
}

void frame() {
    if (!isMenuOpen() && !neverHungry && !neverTired && !isShown) {
        return;
    }
    Fitness::search();
    keepFull();
    const Fitness fitness = Fitness::ofPlayed();
    if (!fitness) {
        return;
    }
    food = fitness.food();
    rest = fitness.rest();
    if (isShown) {
        show();
    }
}

constexpr IntRange levelRange = {.min = 0, .max = full, .step = 5, .initial = full};

constexpr Setting settings[] = {
    {"never_hungry", neverHungry, false},
    {"never_tired", neverTired, false},
    {"hunger_on_screen", isShown, false},
};

constexpr const OffsetId *known = needs<menu::addresses::fitnessMemory>;

constexpr Item items[] = {
    Number("食物", food, levelRange, "%")
        .onChange([] { Fitness::ofPlayed().setFood(food); })
        .needs(known)
        .about("0 时，游戏会让你感到饥饿：生命值恢复得较慢。一顿饭就饱了"),
    Number("休息", rest, levelRange, "%")
        .onChange([] { Fitness::ofPlayed().setRest(rest); })
        .needs(known)
        .about("0 时，游戏会让你感到疲倦：耐力恢复得更慢。睡眠将其填满"),
    Toggle("永不饥饿", neverHungry).needs(known).about("让杰森和露西亚的食物保持在100%"),
    Toggle("永不疲倦", neverTired).needs(known).about("保持 Jason 和 Lucia 的其余部分处于 100%"),
    Toggle("在屏幕上显示", isShown).needs(known).about("在小地图旁边显示食物和休息"),
};

} // namespace

const Feature hungerFeature = {.settings = settings, .init = Fitness::forget, .frame = frame};

const Page hungerPage = {.title = "饥饿与疲劳", .items = items};
