#include "tree/tree.hpp"

#include "misc/misc.hpp"
#include "misc/nearby_pages.hpp"
#include "particles/particles.hpp"
#include "spooner/around.hpp"
#include "spooner/spooner.hpp"

using namespace ol;

namespace {

constexpr Part particlesParts[] = {
    particleRows,
    Section("更多"),
    moreParticleRows,
};
Page particlesPage = {.title = "粒子"};

constexpr Part objectsParts[] = {
    spawnObjectRows,
    Submenu("附近物体", nearbyObjectsPage)
        .foundBy("nearby props")
        .about("移动它们、冻结它们、炸毁它们等等"),
    Submenu("复制或移除物体", aroundPage)
        .foundBy("delete props")
        .about("列出 40 m 范围内的物体；去那里，复制它或移除它"),
    Submenu("观察对象", inspectorPage).about("告诉您它是什么，并让您复制、冻结或移除它"),
    Submenu("粒子", particlesPage)
        .foundBy("fx effects")
        .about("火灾、烟雾、火花以及对您或您的载具的其他影响"),
    Section("我添加的内容"),
    spawnedThingRows,
};

} // namespace

Page objectsTree = {.title = "物体与特效"};

namespace {

constexpr ArrangedPage pages[] = {
    {particlesPage, particlesParts},
    {objectsTree, objectsParts},
};

} // namespace

const ArrangedPages objectsPages = pages;
