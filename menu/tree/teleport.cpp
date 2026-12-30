#include "tree/tree.hpp"

#include "teleport/locations.hpp"
#include "teleport/teleport.hpp"

using namespace ol;

namespace {

constexpr Part teleportParts[] = {
    teleportRows,
    Submenu("我的地点", placesPage).about("转到您保存的位置，或保存您所在的位置").foundBy("saved"),
    Section("前往"),
    Submenu("地图上最近", mapLocationsPage)
        .about("游戏在地图上显示的所有内容，从最近的开始"),
    Submenu("地点", locationsPage).about("商店、食品、运动、车库、酒店等（按种类）"),
    Submenu("建筑内部", buildingsPage)
        .about("基地、办公室、俱乐部和洞穴，以及门被锁着的地方"),
    Submenu("收集品", collectiblesPage).about("一地又一地，能找到什么"),
    Submenu("跳跃与景点", sightsPage)
        .about("特技跳跃、飞刀飞行、定点跳伞、雕像、沉船和观景点"),
    Submenu("隐藏地图", hiddenMapsPage).about("游戏仅在某些任务中显示的地方"),
    Submenu("载具", toVehiclesPage)
        .foundBy("cars")
        .about("为您安排最近的载具，您的最后一辆车或私人载具"),
    Submenu("向前与向上", heightPage)
        .foundBy("steps wall")
        .about("穿过墙壁，进入高空，或者到达太空"),
    Section("选项"),
    autoTeleportRows,
};

} // namespace

Page teleportTree = {.title = "传送"};

namespace {

constexpr ArrangedPage pages[] = {
    {teleportTree, teleportParts},
};

} // namespace

const ArrangedPages teleportPages = pages;
