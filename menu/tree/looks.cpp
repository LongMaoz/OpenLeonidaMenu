#include "tree/tree.hpp"

#include "adult/adult.hpp"
#include "self/model.hpp"
#include "self/others_dresser.hpp"
#include "self/self.hpp"
#include "self/wardrobe.hpp"
#include "who/who.hpp"

using namespace ol;

namespace {

constexpr Part clothesParts[] = {
    clothesRows,
};
Page clothesPage = {.title = "服装"};

constexpr Part faceParts[] = {
    faceRows,
};
Page facePage = {.title = "表情"};

constexpr Part modelParts[] = {
    modelRows, Section("选项"), modelOptionRows, Section("附身"), possessRows,
};
Page modelPage = {.title = "变身他人"};

constexpr Part looksParts[] = {
    whoRows,
    randomOutfitRows,
    othersOutfitRows,
    who::forEverybody(Submenu("服装", clothesPage).about("商店里卖的所有东西，一件一件")),
    hairRows,
    who::forEverybody(Submenu("表情", facePage).about("化妆、眼睛、指甲和脸型")),
    tattooRows,
    bodyAndOutfitRows,
    savedOutfitRows,
    who::forPlayer(
        Submenu("变身他人", modelPage).foundBy("model ped swap").about("扮演任何其他人或动物")),
    who::forPlayer(Submenu("成人", playerAdultPage).icon(icons::person)),
    who::forPlayer(Section("选项")),
    outfitOptionRows,
    resetOutfitRows,
};

} // namespace

Page looksTree = {
    .title = "服装与外观",
    .opened = [](const Page &page) { who::open(page, mayBeDressed); },
    .hasFixedRows = true,
};

namespace {

constexpr ArrangedPage pages[] = {
    {clothesPage, clothesParts},
    {facePage, faceParts},
    {modelPage, modelParts},
    {looksTree, looksParts},
};

} // namespace

const ArrangedPages looksPages = pages;
