#include "settings/settings.hpp"

using namespace ol;

namespace {

constexpr Item allOffItems[] = {
    Action("禁用所有模组", switchAllOff)
        .foundBy("reset turn off everything")
        .about("关闭一切改变游戏规则的东西；菜单的设置保持不变"),
    Action("撤销：禁用所有模组", undoAllOff)
        .about("再次打开关闭的内容，直到游戏关闭"),
};

constexpr Item lookSettingItems[] = {
    Choice("主题", config.theme.accent, themeNames)
        .icon(icons::brush)
        .color([](const Item & /*item*/) { return colorOf(config.theme, ColoredPart::Message); })
        .about("您自己的进入控制台设置旁边的“主题”文件夹"),
    Submenu("颜色与字体", colorsPage)
        .icon(icons::brush)
        .about("您自己的菜单颜色及其文本的外观"),
    Submenu("布局", layoutPage).icon(icons::laptop).about("菜单在哪里、有多大以及显示什么"),
};

constexpr Item shortcutItems[] = {
    Submenu("热键", hotkeysPage).about("按住R3和R1并按另一个按钮，而不打开菜单"),
    Submenu("快捷轮盘", quickWheelPage)
        .about("游戏时快捷轮盘最多可放 40 行菜单；在任意行按 △ 键可添加"),
};

constexpr Item buttonItems[] = {
    Choice("打开菜单：左键", config.openLeft, openLeftNames)
        .about("与右键一起按下可打开菜单"),
    Choice("打开菜单：右键", config.openRight, openRightNames)
        .about("与左按钮一起按下可打开菜单"),
    Toggle("使用 R3 搜索", config.search)
        .needs(needs<typingNeeds>)
        .about("在此页面及其下面的页面上按名称查找行"),
};

constexpr Item connectionItems[] = {
    Toggle("允许外部程序", config.otherPrograms)
        .foundBy("http api network")
        .about("网络上的每个应用程序和网页都可以使用此菜单：端口 8114 上的 HTTP API"),
    Toggle("允许外部输入", config.externalInput)
        .foundBy("enable controller")
        .about("程序可以像手柄一样在端口 8115 上运行；不是 HTTP API 的一部分"),
};

} // namespace

const Rows allOffRows = allOffItems;
const Rows lookSettingRows = lookSettingItems;
const Rows shortcutRows = shortcutItems;
const Rows buttonRows = buttonItems;
const Rows connectionRows = connectionItems;
