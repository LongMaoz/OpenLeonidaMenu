#include "tree/tree.hpp"

#include "common/bring_vehicle.hpp"
#include "misc/nearby_pages.hpp"
#include "vehicle/delivery.hpp"
#include "vehicle/garage.hpp"
#include "vehicle/handling.hpp"
#include "vehicle/owned.hpp"
#include "vehicle/vehicle.hpp"

using namespace ol;

namespace {

constexpr Part getVehicleParts[] = {
    getVehicleRows,
    Submenu("获得载具时", spawnOptionsPage)
        .about("立刻坐进去，一种随机的颜色，之前的会发生什么"),
    deleteSpawnRows,
};
Page getVehiclePage = {.title = "获取载具"};

constexpr Part personalVehiclesParts[] = {
    savedVehicleRows, Section("地图标记"), personalVehicleRows, Section("上一辆载具"), lastCarRows,
};
Page personalVehiclesPage = {.title = "个人载具"};

constexpr Part glowParts[] = {
    neonRows,
    carLookRows,
};
Page glowPage = {.title = "灯光与发光", .opened = showNeon, .hasFixedRows = true};

constexpr Part customizeParts[] = {
    customizeRows,
    Submenu("灯光与发光", glowPage).about("霓虹灯、轮胎烟雾和透明载具"),
    Section("车牌"),
    plateRows,
    Section("同时"),
    maxOutRows,
};
Page customizePage = {.title = "自定义"};

constexpr Part handlingParts[] = {
    speedRows,
    driftRows,
    stickToGroundRows,
    handlingRows,
};
Page handlingPage = {.title = "操控与速度"};

constexpr Part boostParts[] = {
    boostRows,
    stuntRows,
};
Page boostPage = {.title = "加速、跳跃与飞行"};

constexpr Part doorsParts[] = {
    doorAndLightRows,
    Section("座位"),
    seatRows,
};
Page doorsPage = {.title = "车门、车灯与座椅"};

constexpr Part fixParts[] = {
    cleanVehicleRows,
};
Page fixPage = {.title = "修复与清洁"};

constexpr Part helpParts[] = {
    drivingHelpRows,
    Section("速度表"),
    speedometerRows,
};
Page helpPage = {.title = "驾驶辅助"};

constexpr Part troubleParts[] = {
    carWeaponRows, carForcefieldRows, crowdRows, troubleRows, Section("破坏"), breakVehicleRows,
};
Page troublePage = {.title = "武器与麻烦"};

constexpr Part towingParts[] = {
    trailerRows,
    carryRows,
};
Page towingPage = {.title = "牵引与搬运"};

constexpr Part vehiclesParts[] = {
    quickFixRows,
    vehicleGodRows,
    deliveryRows,
    Submenu("获取载具", getVehiclePage)
        .foundBy("spawn cars")
        .about("游戏中的任何载具，就在您面前"),
    Submenu("车库", ownedVehiclesPage)
        .foundBy("my owned cars")
        .needs(needs<ownedVehiclesNeeds, Player::teleportNeeds, nearbyNeeds, bringVehicleNeeds>)
        .about("您在游戏中拥有的载具，如您的手机所列"),
    Submenu("个人载具", personalVehiclesPage)
        .foundBy("my cars")
        .about("您使用此菜单保存的菜单、地图上标记的菜单以及您最后驾驶的菜单"),
    Submenu("自定义", customizePage).about("零件、油漆、车轮、车灯和车牌"),
    Submenu("操控与速度", handlingPage).about("更快、更强的抓地力、更好的刹车，或者专为漂移而设计"),
    Submenu("加速、跳跃与飞行", boostPage).about("硝基、跳跃、特技以及空中或水上驾驶"),
    Submenu("保护", protectionPage).about("没有凹痕，没有漏气，并且永远不会耗尽燃料"),
    Submenu("车门、车灯与座椅", doorsPage).about("还有窗户、发动机、警报器和警报器"),
    Submenu("修复与清洁", fixPage).about("修理发动机、加满油或清洗"),
    Submenu("驾驶辅助", helpPage).about("让游戏驾驶，限速器和车速表"),
    Submenu("武器与麻烦", troublePage).about("从你的车上射击、将他人推开或破坏它"),
    Submenu("牵引与搬运", towingPage).about("拖车以及随您携带的载具"),
    Submenu("附近载具", nearbyVehiclesPage)
        .foundBy("nearby cars")
        .icon(icons::car)
        .about("阻止它们、重新粉刷它们、炸毁它们等等"),
};

} // namespace

Page vehiclesTree = {.title = "载具"};

namespace {

constexpr ArrangedPage pages[] = {
    {getVehiclePage, getVehicleParts},
    {personalVehiclesPage, personalVehiclesParts},
    {glowPage, glowParts},
    {customizePage, customizeParts},
    {handlingPage, handlingParts},
    {boostPage, boostParts},
    {doorsPage, doorsParts},
    {fixPage, fixParts},
    {helpPage, helpParts},
    {troublePage, troubleParts},
    {towingPage, towingParts},
    {vehiclesTree, vehiclesParts},
};

} // namespace

const ArrangedPages vehiclesPages = pages;
