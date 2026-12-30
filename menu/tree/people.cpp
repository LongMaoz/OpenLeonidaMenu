#include "tree/tree.hpp"

#include "adult/adult.hpp"
#include "bodyguard/bodyguard.hpp"
#include "misc/nearby_pages.hpp"
#include "self/self.hpp"
#include "spooner/peds.hpp"

using namespace ol;

namespace {

constexpr Part guardLooksParts[] = {
    guardWeaponRows,
    guardLookRows,
    Submenu("成人", bodyguardAdultPage).icon(icons::person),
};
Page guardLooksPage = {.title = "武器与服装", .opened = listOutfits, .hasFixedRows = true};

constexpr Part removeGuardsParts[] = {
    removeGuardRows,
};
Page removeGuardsPage = {.title = "移除保镖"};

constexpr Part bodyguardsParts[] = {
    spawnGuardRows,
    Section("行为方式"),
    guardBehaviourRows,
    Section("更多"),
    Submenu("武器与服装", guardLooksPage).about("您的保镖携带和穿着什么"),
    Submenu("移除保镖", removeGuardsPage).foundBy("delete dismiss").about("其中之一，或同时全部"),
    reviveRows,
};
Page bodyguardsPage = {.title = "保镖"};

constexpr Part convoyParts[] = {
    convoyRows,
    guardsInMyCarRows,
    Section("司机"),
    chauffeurRows,
};
Page convoyPage = {.title = "车队与司机"};

constexpr Part companyParts[] = {
    cloneOfMeRows, cloneMyselfRows, deleteCloneRows, Section("乘客"), passengerRows, Section("宠物"), petRows,
};
Page companyPage = {.title = "同伴与宠物"};

constexpr Part enemiesParts[] = {
    enemyRows,
};
Page enemiesPage = {.title = "敌人"};

constexpr Part spawnPeopleParts[] = {
    Submenu("选择对象", pedsPage).foundBy("spawn peds").about("游戏中的每个角色和动物（按组）"),
    animalRows,
};
Page spawnPeoplePage = {.title = "添加人物与动物"};

constexpr Part peopleParts[] = {
    Submenu("保镖", bodyguardsPage).foundBy("spawn").about("追随你并为你而战的人"),
    Submenu("车队与司机", convoyPage)
        .foundBy("cars")
        .about("开车在你身后的保镖，以及开车送你的人"),
    Submenu("同伴与宠物", companyPage).about("你、乘客和狗的克隆体"),
    Submenu("敌人", enemiesPage).about("派遣攻击者追击你，或派出哨兵"),
    Submenu("附近人物", nearbyPeoplePage)
        .foundBy("nearby peds npcs")
        .icon(icons::people)
        .about("告诉他们该做什么、武装他们、冻结他们等等"),
    Submenu("添加人物与动物", spawnPeoplePage)
        .foundBy("spawn peds")
        .about("把任何人放在你旁边，或者让动物从天上掉下来"),
    Section("所有人"),
    followerRows,
    spawnedPedRows,
};

} // namespace

Page peopleTree = {.title = "人物"};

namespace {

constexpr ArrangedPage pages[] = {
    {guardLooksPage, guardLooksParts},   {removeGuardsPage, removeGuardsParts},
    {bodyguardsPage, bodyguardsParts},   {convoyPage, convoyParts},
    {companyPage, companyParts},         {enemiesPage, enemiesParts},
    {spawnPeoplePage, spawnPeopleParts}, {peopleTree, peopleParts},
};

} // namespace

const ArrangedPages peoplePages = pages;
