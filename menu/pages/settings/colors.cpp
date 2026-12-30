#include "settings/settings.hpp"

using namespace ol;

namespace {

constexpr IntRange channelRange = {.min = 0, .max = 255, .step = 5, .initial = 0};

int32_t part; /* index into coloredPartNames */
int32_t red;
int32_t green;
int32_t blue;

uint32_t currentColor() {
    return colorOf(config.theme, static_cast<ColoredPart>(part));
}

/* The sliders follow the color that the part has now. */
void readColor() {
    const uint32_t color = currentColor();
    red = static_cast<int32_t>((color >> 16U) & 0xFFU);
    green = static_cast<int32_t>((color >> 8U) & 0xFFU);
    blue = static_cast<int32_t>(color & 0xFFU);
}

void writeColor(const Item & /*item*/) {
    config.theme.colors[part] =
        rgb(static_cast<uint32_t>(red), static_cast<uint32_t>(green), static_cast<uint32_t>(blue));
}

constexpr Item colorItems[] = {
    Choice("部位", part, coloredPartNames)
        .onChange([](const Item & /*item*/) { readColor(); })
        .about("菜单中您指定颜色的部分"),
    Number("红色", red, channelRange).onChange(writeColor).about("从 0（无）到 255（最多）"),
    Number("绿色", green, channelRange).onChange(writeColor).about("从 0（无）到 255（最多）"),
    Number("蓝色", blue, channelRange).onChange(writeColor).about("从 0（无）到 255（最多）"),
    Info("颜色",
         [](TextWriter &out) {
             const uint32_t own = config.theme.colors[part];
             if (own == noColor) {
                 out.append("of the theme");
             } else {
                 out.append(HexColor{own});
             }
         })
        .color([](const Item & /*item*/) { return currentColor(); })
        .about("该部分现在的颜色"),
    Action("使用主题颜色",
           [] {
               config.theme.colors[part] = noColor;
               readColor();
           })
        .about("这部分再次紧扣主题"),
};

constexpr Page ownColorsPage = {
    .title = "自定义颜色",
    .items = colorItems,
    .opened = [](const Page & /*page*/) { readColor(); },
};

constexpr Item items[] = {
    Submenu("自定义颜色", ownColorsPage).about("菜单的每个部分都有自己的颜色"),
    Number("背景不透明度", config.theme.backgroundOpacity, layout::backgroundOpacity, "%")
        .shows(orOfTheme)
        .about("100%时你无法透过它看到游戏"),
    Choice("标题字体", config.theme.titleFont, fontNames).about("对于顶部的页面名称"),
    Choice("行字体", config.theme.rowFont, fontNames).foundBy("option text").about("对于菜单的行"),
    Action("重置颜色与字体", resetColorsAndFonts)
        .about("此页面上的所有内容都会返回到其第一个值；主题依然存在"),
};

} // namespace

const Page colorsPage = {.title = "颜色与字体", .items = items};
