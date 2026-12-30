#include "spooner/spooner.hpp"

#include "common/map_mark.hpp"
#include "common/spawned.hpp"
#include "spooner/around.hpp"
#include "spooner/made.hpp"
#include "spooner/objects.hpp"
#include "spooner/peds.hpp"

using namespace ol;

namespace {

bool isHeld; /* whether they stay in place when something hits them */
Spawned<Entity, 64> placed;

void hold(const Entity &prop) {
    menu::natives::entityHold.call(prop, isHeld);
}

void appeared(const Entity &prop) {
    if (!prop) {
        showProblem("The object did not load. Try again.");
        return;
    }
    natives::entityKeep.call(prop, true, 0);
    hold(prop);
    placed.add(prop);
}

void deleteLastObject() {
    if (!placed.removeLast()) {
        showProblem("There is nothing to remove.");
    }
}

void deleteLastSpawned() {
    if (!deleteLastPed()) {
        showProblem("There is nobody to remove.");
    }
}

void deleteSpawnedPeds() {
    if (!deleteAllPeds()) {
        showProblem("There is nobody to remove.");
    }
}

void deleteEverything() {
    placed.removeAll();
    deleteAllPeds();
}

void changeHold() {
    placed.forgetGone();
    for (const Entity &prop : placed) {
        hold(prop);
    }
}

/* --- On the map ------------------------------------------------------------------------------ */

bool isOnMap;

template <int32_t most> class Marks {
  public:
    template <typename T> void show(List<const T> entities) {
        int32_t used = 0;
        for (const T &entity : entities) {
            if (used < most) {
                marks_[used].show(objectPosition(entity.object()));
                used++;
            }
        }
        hideFrom(used);
    }

    void hide() { hideFrom(0); }

  private:
    void hideFrom(int32_t first) {
        for (int32_t i = first; i < most; i++) {
            marks_[i].hide();
        }
    }

    MapMark marks_[most];
};

Marks<64> objectMarks;
Marks<32> pedMarks;

void frame() {
    constexpr uint32_t framesBetween = 30;
    if (!isOnMap) {
        objectMarks.hide();
        pedMarks.hide();
    } else if (frameNumber() % framesBetween == 0) {
        placed.forgetGone();
        objectMarks.show<Entity>(placed);
        pedMarks.show(spawnedPeds());
    }
}

/* --- The page -------------------------------------------------------------------------------- */

extern Page objectsPage;

void openGroups(const Page & /*page*/) {
    static Catalog objects;
    objects = {
        .groups = objectGroups,
        .choose = [](const CatalogEntry &entry) { spawnObject(entry.id); },
        .needs = needs<propNeeds>,
    };
    objects.open(objectsPage);
}

Page objectsPage = {.title = "添加物体", .opened = openGroups, .keepsRows = true};

constexpr Setting settings[] = {
    {"freeze_objects", isHeld, false},
    {"spooner_on_map", isOnMap, false},
};

constexpr const OffsetId *removeNeeds = needs<Entity::removeNeeds>;

constexpr Item spawnObjectItems[] = {
    Submenu("添加物体", objectsPage)
        .foundBy("spawn props")
        .about("游戏内容，按组划分；他们出现在你面前"),
};

constexpr Item spawnedThingItems[] = {
    Submenu("我添加的所有内容", madePage)
        .foundBy("spawned delete")
        .needs(needs<menu::natives::entityAttached>)
        .about("前往每一个，将其带给您或将其移除"),
    Toggle("冻结我的物体", isHeld)
        .foundBy("spawned")
        .onChange(changeHold)
        .needs(needs<menu::natives::entityHold>)
        .about("当有东西击中它们时，它们会留在原地"),
    Toggle("在地图上显示我添加的内容", isOnMap)
        .foundBy("spawned blips")
        .needs(needs<mapMarkNeeds>)
        .about("您添加的每个物体、人物和动物的标记"),
    Action("移除最后一个物体", deleteLastObject)
        .foundBy("delete spawned")
        .needs(removeNeeds)
        .about("您最后添加的那个"),
    Action("移除我所有物体", [] { placed.removeAll(); })
        .foundBy("delete spawned")
        .needs(removeNeeds)
        .about("仅那些您添加的"),
    Action("移除最后一个人物", deleteLastSpawned)
        .foundBy("delete ped spawned")
        .needs(removeNeeds)
        .about("或者最后一个动物，如果你后来添加的话"),
    Action("移除我的人物与动物", deleteSpawnedPeds)
        .foundBy("delete peds spawned")
        .needs(removeNeeds)
        .about("那些你添加的，还有下雨的动物"),
    Action("移除我添加的所有内容", deleteEverything)
        .foundBy("delete spawned")
        .needs(removeNeeds)
        .about("我所有的物品、人和动物；载具和保镖停留"),
};

} // namespace

void spawnObject(uint64_t model) {
    constexpr float distance = 4.0F; /* metres */
    constexpr float below = 0.8F;
    const Player player = Player::current();
    const Vec3 forward = player.forward();
    const Vec3 step = {.x = forward.x * distance, .y = forward.y * distance, .z = -below};
    if (!requestProp({.model = model, .position = player.position() + step, .forward = forward}, appeared)) {
        showProblem("Wait for the last object to appear.");
    }
}

const Feature spoonerFeature = {.settings = settings, .frame = frame};

const Rows spawnObjectRows = spawnObjectItems;
const Rows spawnedThingRows = spawnedThingItems;
