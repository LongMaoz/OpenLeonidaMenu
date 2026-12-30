#include "tree/tree.hpp"

#include "self/condition.hpp"
#include "self/self.hpp"
#include "weapon/weapon.hpp"

using namespace ol;

namespace {

constexpr Part toughnessParts[] = {
    healthRows,
    seatbeltRows,
    painSoundRows,
};
Page toughnessPage = {.title = "生存能力"};

constexpr Part bodyParts[] = {
    cleanBodyRows,
    Submenu("潮湿、受伤、着火", conditionPage).about("你看起来多湿、多脏、多受伤"),
    suicideRows,
};
Page bodyPage = {.title = "身体状态"};

constexpr Part runParts[] = {
    runJumpRows,
    swimFallRows,
    walkStyleRows,
};
Page runPage = {.title = "奔跑与跳跃"};

constexpr Part flyParts[] = {
    flyRows,
    glideRows,
    parachuteRows,
    Section("穿墙"),
    noClipRows,
    thinBodyRows,
    Section("水面与水下"),
    walkOnWaterRows,
};
Page flyPage = {.title = "任意飞行与行走"};

constexpr Part powersParts[] = {
    powerRows, floatingCarRows, explodeMyselfRows, Section("力场"), forcefieldRows,
};
Page powersPage = {.title = "超能力"};

constexpr Part playerParts[] = {
    healRows,
    Submenu("生存能力", toughnessPage).about("无限的生命值、耐力、专注力和呼吸"),
    Submenu("身体状态", bodyPage).about("生命值、污垢、汗水、伤口和火灾"),
    Submenu("饥饿与疲劳", hungerPage).about("您的饱腹程度和休息程度"),
    Submenu("食物、饮料与药品", consumablesPage).about("吃的、喝的、带的一切都是免费的"),
    Submenu("奔跑与跳跃", runPage).about("更快、更高以及你的行走方式"),
    Submenu("任意飞行与行走", flyPage).about("飞行、滑行、穿墙、水上行走"),
    Submenu("超能力", powersPage).about("粉碎、力场、漂浮载具等等"),
};

} // namespace

Page playerTree = {.title = "玩家"};

namespace {

constexpr ArrangedPage pages[] = {
    {toughnessPage, toughnessParts}, {bodyPage, bodyParts},     {runPage, runParts}, {flyPage, flyParts},
    {powersPage, powersParts},       {playerTree, playerParts},
};

} // namespace

const ArrangedPages playerPages = pages;
