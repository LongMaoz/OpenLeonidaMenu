#include "tree/tree.hpp"

#include "world/world.hpp"

using namespace ol;

namespace {

constexpr Part streetsParts[] = {
    trafficDensityRows, densityRows,
    Section("交通"), trafficRows,
    Section("人物"),  Submenu("保护人物", pedGodPage).about("没有什么会伤害你选择的人"),
};
Page streetsPage = {.title = "交通与行人"};

constexpr Part gravityParts[] = {
    gravityRows,
    Section("黑洞"),
    blackHoleRows,
};
Page gravityPage = {.title = "重力与黑洞"};

constexpr Part skyParts[] = {
    skyRows,
    lightningRows,
    blackoutRows,
};
Page skyPage = {.title = "天空与闪电"};

constexpr Part chaosParts[] = {
    chaosRows,
    Section("大爆炸"),
    bigBangRows,
};
Page chaosPage = {.title = "混乱"};

constexpr Part zombiesParts[] = {
    zombieRows,
};
Page zombiesPage = {.title = "僵尸"};

constexpr Part worldParts[] = {
    Submenu("天气", weatherPage).about("采它，留它，置雪风雾"),
    Submenu("时间与慢动作", timePage).about("设置时钟，停止它，或者放慢一切"),
    Submenu("水", waterPage).about("大海的波浪、颜色和高度"),
    Submenu("交通与行人", streetsPage).about("有多少人，以及他们的行为方式"),
    Submenu("重力与黑洞", gravityPage).about("较弱或没有，以及一个将所有东西都吸进去的洞"),
    Submenu("天空与闪电", skyPage).about("流星、烟花、闪电和停电"),
    Submenu("混乱", chaosPage).about("随机的麻烦、狂野的人和大爆炸"),
    Submenu("僵尸", zombiesPage).about("周围的人都变成僵尸了"),
    Submenu("清空区域", clearPage).about("移走您周围的人、载具或物体"),
    masterKeyRows,
};

} // namespace

Page worldTree = {.title = "世界"};

namespace {

constexpr ArrangedPage pages[] = {
    {streetsPage, streetsParts}, {gravityPage, gravityParts}, {skyPage, skyParts},
    {chaosPage, chaosParts},     {zombiesPage, zombiesParts}, {worldTree, worldParts},
};

} // namespace

const ArrangedPages worldPages = pages;
