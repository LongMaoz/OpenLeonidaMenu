#include "misc/colours.hpp"

#include "common/lowest_is.hpp"
#include "common/picture_change.hpp"

using namespace ol;

namespace {

constexpr IntRange percentRange = {.min = 0, .max = 200, .step = 5, .initial = 100};

int32_t red;
int32_t green;
int32_t blue;
int32_t look;

/* How much there is of each, 1 for as it is. */
struct Colours {
    float red = 1.0F;
    float green = 1.0F;
    float blue = 1.0F;
    float saturation = 1.0F;

    friend constexpr bool operator==(const Colours &, const Colours &) = default;
};

constexpr const char *lookNames[] = {
    "关闭", "黑白", "复古棕", "金色", "冷色", "褪色", "鲜艳", "霓虹", "荧光绿", nullptr,
};
constexpr Colours looks[] = {
    {},
    {.saturation = 0.0F},
    {.red = 1.15F, .green = 0.95F, .blue = 0.65F, .saturation = 0.0F},
    {.red = 1.15F, .green = 1.0F, .blue = 0.75F, .saturation = 1.1F},
    {.red = 0.8F, .green = 0.95F, .blue = 1.2F, .saturation = 0.9F},
    {.saturation = 0.45F},
    {.saturation = 1.5F},
    {.red = 1.2F, .green = 0.85F, .blue = 1.25F, .saturation = 1.5F},
    {.red = 0.8F, .green = 1.2F, .blue = 0.65F, .saturation = 0.8F},
};
static_assert(count(lookNames) == count(looks) + 1, "one name for each look");

/* Only the screen for calibrating the TV needs this one. The game keeps writing to some of the others. */
BorrowedChange change(0x4d613fa2, 7);

constexpr auto colourNeeds = listOf<borrowedChangeNeeds, menu::values::pictureColors>;

PictureChange::Number numberAt(int32_t place, float value) {
    return {
        .id = static_cast<uint32_t>(menu::values::pictureColors.get() + place),
        .value = value,
        .unknown = place == 0 ? 1.0F : 0.0F,
    };
}

void show(const Colours &colours) {
    const PictureChange::Number isUsed = numberAt(0, 1.0F);
    change.show({
        isUsed,
        numberAt(0x8, colours.red),
        numberAt(0x9, colours.green),
        numberAt(0xa, colours.blue),
        /* This is left to its own slider unless a look changes it. */
        colours.saturation == 1.0F ? isUsed : numberAt(0x13, colours.saturation),
    });
}

float partOf(int32_t percent) {
    return static_cast<float>(percent) / 100.0F;
}

void frame() {
    if (!areKnown(needs<colourNeeds>)) {
        return;
    }
    Colours wanted = looks[look];
    wanted.red *= partOf(red);
    wanted.green *= partOf(green);
    wanted.blue *= partOf(blue);
    if (wanted != Colours{}) {
        show(wanted);
    } else {
        change.hide(numberAt(0, 0.0F));
    }
}

void reset() {
    look = 0;
    red = green = blue = percentRange.initial;
}

constexpr Setting settings[] = {
    {"colour_look", look, lookNames, 0},
    {"colour_red", red, percentRange},
    {"colour_green", green, percentRange},
    {"colour_blue", blue, percentRange},
};

constexpr Item items[] = {
    Action("重置颜色", reset).about("图片又恢复正常颜色了"),
    Choice("外观", look, lookNames).needs(needs<colourNeeds>).about("下面三行进一步改变它"),
    Number("红色", red, percentRange, "%")
        .shows(percentOfNormal)
        .needs(needs<colourNeeds>)
        .about("图片有多少红色； 100%是正常的"),
    Number("绿色", green, percentRange, "%")
        .shows(percentOfNormal)
        .needs(needs<colourNeeds>)
        .about("图片中有多少绿色； 100%是正常的"),
    Number("蓝色", blue, percentRange, "%")
        .shows(percentOfNormal)
        .needs(needs<colourNeeds>)
        .about("图片有多少蓝色； 100%是正常的"),
};

} // namespace

const Feature coloursFeature = {.settings = settings, .init = [] { change.reset(); }, .frame = frame};

const Page coloursPage = {.title = "颜色", .items = items};
