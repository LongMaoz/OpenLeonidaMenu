#include "tree/tree.hpp"

#include "misc/misc.hpp"
#include "stats/stats.hpp"
#include "world/world.hpp"

using namespace ol;

namespace {

constexpr Part moneyParts[] = {
    cashRows,
    Section("银行"),
    bankRows,
};
Page moneyPage = {.title = "金钱"};

constexpr Part unlockParts[] = {
    revealMapRows,
    safeCodeRows,
};
Page unlockPage = {.title = "永久解锁"};

constexpr Part storyParts[] = {
    Submenu("任务", missionsPage).about("每一项任务，是否完成以及从哪里开始"),
    Submenu("金钱", moneyPage).about("添加或移除银行中的现金和金钱"),
    characterRows,
    Submenu("永久解锁", unlockPage).about("整个地图和所有安全代码；它保留在你的保存中"),
};

} // namespace

Page storyTree = {.title = "剧情与进度"};

namespace {

constexpr ArrangedPage pages[] = {
    {moneyPage, moneyParts},
    {unlockPage, unlockParts},
    {storyTree, storyParts},
};

} // namespace

const ArrangedPages storyPages = pages;
