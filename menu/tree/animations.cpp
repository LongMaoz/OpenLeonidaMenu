#include "tree/tree.hpp"

#include "adult/adult.hpp"
#include "animations/animations.hpp"
#include "animations/behaviour.hpp"
#include "animations/paired.hpp"
#include "animations/people.hpp"
#include "bodyguard/bodyguard.hpp"
#include "who/who.hpp"

using namespace ol;

namespace {

constexpr Part animationsParts[] = {
    whoRows,
    animationRows,
    who::forPlayer(Submenu("与他人", pairedPage).about("两人移动：您和最近的人")),
    favouriteClipRows,
    who::forPlayer(Submenu("表情与走路", facePage).about("你脸上的情绪以及你走路的方式")),
    walkToWaypointRows,
    who::forPlayer(Submenu("成人", adultAnimationsPage).icon(icons::person)),
    Section("选项"),
    clipOptionRows,
};

} // namespace

Page animationsTree = {
    .title = "动作",
    .opened = [](const Page &page) { who::open(page, animated::mayPlay); },
    .hasFixedRows = true,
};

namespace {

constexpr ArrangedPage pages[] = {
    {animationsTree, animationsParts},
};

} // namespace

const ArrangedPages animationsPages = pages;
