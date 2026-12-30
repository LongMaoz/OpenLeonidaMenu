#include "teleport/locations.hpp"

using namespace ol;

namespace {

void go(const CatalogEntry &entry) {
    constexpr float middle = 1.0F; /* of the player, above the ground */
    Vec3 position = positionOf(entry);
    if (position.z <= unknownHeight) {
        Player::teleport(position, Arrival::Ground);
    } else {
        position.z += middle;
        Player::teleport(position);
    }
}

LastUsed lastPlaces;

constexpr Setting settings[] = {
    {"last_places", lastPlaces.numbers()},
};

void goToPlace(const CatalogEntry &entry) {
    lastPlaces.add(entry);
    go(entry);
}

/* Each page has a catalog of its own, as one may be open while another one below it is. */
struct Places {
    Catalog catalog;

    void (*choose)(const CatalogEntry &entry) = go;

    void open(Page &page, List<const CatalogGroup> groups, const Item *above = nullptr) {
        catalog = {
            .groups = groups,
            .choose = choose,
            .needs = needs<Player::teleportNeeds>,
            .above = above,
            .gameNameOf = secretNameOf,
        };
        catalog.open(page);
    }
};

Places cards;
Places collectibles;
Places sights;

/* --- Places ---------------------------------------------------------------------------------- */

/* The order of placeKinds */
constexpr const char *kindNames[] = {
    "商店",  "美食与夜生活", "娱乐与运动",       "载具与加油站",   "住宅与酒店",
    "旅行", "城市与金融",     "警察与禁区", "工业与景点",
};
constexpr int32_t kindCount = count(kindNames);

template <int32_t kind> void openKind(const Page &page);

template <int32_t kind> Page kindPage = {.title = kindNames[kind], .opened = openKind<kind>, .keepsRows = true};

template <int32_t kind> void openKind(const Page & /*page*/) {
    static Places places = {.catalog = {}, .choose = goToPlace};
    places.open(kindPage<kind>, placeGroups[kind]);
}

template <int32_t kind> constexpr Item kindItem() {
    return Submenu(kindNames[kind], kindPage<kind>);
}

constexpr Item kindItems[] = {
    kindItem<0>(), kindItem<1>(), kindItem<2>(), kindItem<3>(), kindItem<4>(),
    kindItem<5>(), kindItem<6>(), kindItem<7>(), kindItem<8>(),
};
static_assert(count(kindItems) == kindCount, "each kind has its row");

/* Those used last, from any of the kinds, and the kinds below them. */
struct PlaceRows {
    constexpr PlaceRows() {
        for (int32_t i = 0; i < count(items); i++) {
            items[i] = i < LastUsed::rowCount ? LastUsed::emptyRow : kindItems[i - LastUsed::rowCount];
        }
    }

    Item items[LastUsed::rowCount + kindCount];
};
constinit PlaceRows placeRows;

void openPlaces(const Page & /*page*/) {
    static constexpr Catalog all = {
        .choose = goToPlace,
        .needs = needs<Player::teleportNeeds>,
        .gameNameOf = secretNameOf,
    };
    CatalogBranch branches[kindCount];
    for (int32_t i = 0; i < kindCount; i++) {
        branches[i] = {.row = &kindItems[i], .groups = placeGroups[i]};
    }
    lastPlaces.writeRows({placeRows.items, LastUsed::rowCount}, all, branches);
}

/* --- Collectibles ---------------------------------------------------------------------------- */

Page cardsPage = {
    .title = "卡牌",
    .opened = [](const Page & /*page*/) { cards.open(cardsPage, cardGroups); },
    .keepsRows = true,
};

constexpr Item cardsItem = Submenu("卡牌", cardsPage).icon(icons::cards).about("全部 480 张卡片，每套一页");

} // namespace

const Feature locationsFeature = {.settings = settings};

const Page locationsPage = {
    .title = "地点",
    .items = placeRows.items,
    .opened = openPlaces,
    .hasFixedRows = true,
};

Page collectiblesPage = {
    .title = "收集品",
    .opened = [](const Page & /*page*/) { collectibles.open(collectiblesPage, collectibleGroups, &cardsItem); },
    .keepsRows = true,
};

Page sightsPage = {
    .title = "跳跃与景点",
    .opened = [](const Page & /*page*/) { sights.open(sightsPage, sightGroups); },
    .keepsRows = true,
};
