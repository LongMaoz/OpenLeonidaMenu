#include "tree/tree.hpp"

#include "self/self.hpp"
#include "vehicle/vehicle.hpp"
#include "wanted/wanted.hpp"

using namespace ol;

namespace {

constexpr Part policeParts[] = {
    wantedRows,    Section("不被看见、不被听见"), invisibleRows, flashInvisibleRows,
    stepNoiseRows, Section("偷窃载具"),   stealRows,     Section("警察"),
    policeRows,
};

} // namespace

Page policeTree = {.title = "警察与潜行"};

namespace {

constexpr ArrangedPage pages[] = {
    {policeTree, policeParts},
};

} // namespace

const ArrangedPages policePages = pages;
