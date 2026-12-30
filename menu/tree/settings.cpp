#include "tree/tree.hpp"

#include "about/about.hpp"
#include "misc/misc.hpp"
#include "settings/settings.hpp"

using namespace ol;

namespace {

constexpr Part buttonsParts[] = {
    buttonRows,
};
Page buttonsPage = {.title = "按键"};

constexpr Part connectionsParts[] = {
    connectionRows,
};
Page connectionsPage = {.title = "连接"};

constexpr Part settingsParts[] = {
    allOffRows,
    Section("外观"),
    lookSettingRows,
    Section("按键"),
    Submenu("按键", buttonsPage).about("什么打开菜单以及每个按钮的作用"),
    shortcutRows,
    Section("更多"),
    slowMenuRows,
    Submenu("连接", connectionsPage).about("可能使用菜单的其他应用程序和手柄"),
    Submenu("关于", aboutPage).about("菜单和游戏的版本"),
};

} // namespace

Page settingsTree = {.title = "设置", .note = writeMenuVersion};

namespace {

constexpr ArrangedPage pages[] = {
    {buttonsPage, buttonsParts},
    {connectionsPage, connectionsParts},
    {settingsTree, settingsParts},
};

} // namespace

const ArrangedPages settingsPages = pages;
