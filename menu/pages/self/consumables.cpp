#include "self/self.hpp"

#include "self/laid_items.hpp"

using namespace ol;

namespace {

/* The game's own name of an item is also the key of its text. */
constexpr CatalogEntry item(const char *english, const char *name) {
    return {.name = english, .id = textKeyOf(name)};
}

constexpr CatalogEntry food[] = {
    item("开胃小菜", "consumable_food_appetizer_001"),
    item("巴姆的包子", "consumable_food_cake_001"),
    item("格兰诺拉麦片棒", "consumable_food_candy_001"),
    item("糖果盒牛奶巧克力", "consumable_food_candy_bar_001"),
    item("陨石条", "consumable_food_candy_bar_002"),
    item("天使-Os", "consumable_food_cereal_box_001"),
    item("麦片", "consumable_food_cereal_box_003"),
    item("博卡迪洛斯薯片", "consumable_food_chips_bocadillos_001"),
    item("火焰 O's 辣椒片", "consumable_food_chips_flamingos_001"),
    item("玉米球", "consumable_food_chips_maizeballs_001"),
    item("薯片", "consumable_food_chips_phatchips_001"),
    item("四边形芯片", "consumable_food_chips_quads_001"),
    item("贝利亚辣酱", "consumable_food_condiment_001"),
    item("釉面甜甜圈", "consumable_food_donut_001"),
    item("肉馅卷饼", "consumable_food_empanada_001"),
    item("燃料箱蛋白质棒", "consumable_food_energy_bar_001"),
    item("Throb蛋白棒", "consumable_food_energy_bar_002"),
    item("苹果", "consumable_food_fruit_apple_001"),
    item("热狗", "consumable_food_hotdog_001"),
    item("通心粉和奶酪", "consumable_food_mac_and_cheese_001"),
    item("奶酪意大利面", "consumable_food_ready_meal_001"),
    item("三明治", "consumable_food_sandwich_001"),
};

constexpr CatalogEntry drinks[] = {
    item("巴拉乔啤酒", "consumable_drink_beer_bottle_barracho_001"),
    item("德赖希比尔森啤酒", "consumable_drink_beer_bottle_dreich_001"),
    item("拉瓦扎斯啤酒", "consumable_drink_beer_bottle_lavazas_001"),
    item("记录者啤酒", "consumable_drink_beer_bottle_logger_001"),
    item("爱国者啤酒", "consumable_drink_beer_bottle_patriot_001"),
    item("平达霍啤酒", "consumable_drink_beer_bottle_pindayho_001"),
    item("皮斯瓦斯比尔森啤酒", "consumable_drink_beer_bottle_pisswasser_001"),
    item("斯特龙佐啤酒", "consumable_drink_beer_bottle_stronzo_001"),
    item("小便罐", "consumable_drink_beer_can_pisswasser_001"),
    item("小便器 6 件装", "consumable_drink_beer_pack_001"),
    item("爱国者 6 件装", "consumable_drink_beer_pack_002"),
    item("记录仪 6 件装", "consumable_drink_beer_pack_003"),
    item("巴拉乔 6 件装", "consumable_drink_beer_pack_004"),
    item("Lavazas 6 件装", "consumable_drink_beer_pack_005"),
    item("Pindayho 6 件装", "consumable_drink_beer_pack_006"),
    item("蛋白质奶昔", "consumable_drink_bottle_protein_shake_001"),
    item("香槟酒", "consumable_drink_champagne_bottle_low_001"),
    item("星辰之夜香槟", "consumable_drink_champagne_glass_001"),
    item("咖啡（杯）", "consumable_drink_coffee_mug_001"),
    item("咖啡（低）", "consumable_drink_coffee_low_001"),
    item("咖啡（低2）", "consumable_drink_coffee_low_002"),
    item("咖啡（中）", "consumable_drink_coffee_mid_001"),
    item("咖啡（高）", "consumable_drink_coffee_high_001"),
    item("咖啡渣", "consumable_drink_coffee_grounds_001"),
    item("斯普朗克燃料苏打水", "consumable_drink_energy_drink_001"),
    item("冰沙", "consumable_drink_smoothie_001"),
    item("闪电战浆果冰沙", "consumable_drink_smoothie_002"),
    item("闪电战绿色冰沙", "consumable_drink_smoothie_003"),
    item("汽水瓶", "consumable_drink_soda_bottle_001"),
    item("易可乐汽水", "consumable_drink_soda_can_001"),
    item("苏打水", "consumable_drink_soda_can_002"),
    item("谜苏打先生", "consumable_drink_soda_can_003"),
    item("菲兹苏打水", "consumable_drink_soda_can_005"),
    item("CBD苏打水", "consumable_drink_soda_can_cbd_001"),
    item("雨水", "consumable_drink_water_bottle_001"),
    item("麦克白威士忌", "consumable_drink_whiskey_bottle_001"),
    item("红色：深红妓女", "consumable_drink_wine_bottle_red_low_001"),
};

constexpr CatalogEntry medical[] = {
    item("急救箱", "consumable_pocket_first_aid_kit_001"),
    item("创伤套件", "consumable_pocket_trauma_kit_001"),
    item("肾上腺素", "consumable_pocket_bullshark_001"),
    item("僵尸", "consumable_pocket_pills_001"),
    item("能量棒", "consumable_pocket_health_bar_001"),
    item("活力宣言棒", "consumable_pocket_manifestick_001"),
    item("纯粹的Manifestick", "consumable_pocket_manifestick_002"),
    {.name = "防弹衣", .id = 0xa4d3299c},
};

constexpr CatalogEntry other[] = {
    item("弹药包", "consumable_pocket_ammo_bag_001"),
    item("炸药包", "consumable_pocket_explosives_bag_001"),
    item("香烟", "consumable_pocket_cigarettes_001"),
    item("马西索雪茄", "consumable_pocket_cigars_001"),
    item("点滴电子烟", "consumable_pocket_vape_001"),
    item("联合的", "consumable_pocket_weed_420"),
    item("可乐袋", "consumable_pocket_item_001"),
    item("宠物零食 x10", "consumable_pocket_petsnack_001"),
    item("兽药丸", "consumable_pocket_vet_pills_001"),
};

constexpr CatalogGroup groups[] = {
    {.name = "Food", .entries = food},
    {.name = "饮料", .entries = drinks},
    {.name = "医疗及装甲", .entries = medical},
    {.name = "Other", .entries = other},
};

const char *gameNameOf(const CatalogEntry &entry) {
    return gameText(static_cast<uint32_t>(entry.id));
}

int32_t amount;
constexpr IntRange amountRange = {.min = 1, .max = 10, .step = 1, .initial = 1};

int32_t place;
constexpr const char *placeNames[] = {"在我的背包中", "放在地上", nullptr};
constexpr int32_t onGround = 1;

constexpr Item options[] = {
    Number("数量", amount, amountRange).about("每次拿多少个"),
    Choice("使用", place, placeNames)
        .needs(needs<laidItemNeeds>)
        .about("在地面上：如果有空间的话，走过它来捡起它"),
};

void give(const CatalogEntry &entry) {
    if (place == onGround) {
        laidItems::put(static_cast<ItemId>(entry.id), amount);
        return;
    }
    const bool isGiven = Player::current().inventory().giveItem(static_cast<ItemId>(entry.id), amount);
    if (isGiven) {
        showHelp("已放入背包。");
    } else {
        showProblem("游戏没有接受。");
    }
}

void openGroups(const Page & /*page*/) {
    static Catalog consumables;
    consumables = {
        .groups = groups,
        .choose = give,
        .needs = needs<Inventory::itemNeeds>,
        .gameNameOf = gameNameOf,
    };
    consumables.open(consumablesPage);
    static Item rows[count(options) + Catalog::mostGroups];
    int32_t used = 0;
    for (const Item &option : options) {
        rows[used++] = option;
    }
    for (const Item &group : consumablesPage.items) {
        rows[used++] = group;
    }
    consumablesPage.items = {rows, used};
}

constexpr Setting settings[] = {
    {"consumables_amount", amount, amountRange},
    {"consumables_place", place, placeNames, 0},
};

} // namespace

const List<const CatalogEntry> foodItems = food;
const List<const CatalogEntry> drinkItems = drinks;

const Feature consumablesFeature = {.settings = settings, .init = laidItems::reset, .frame = laidItems::update};

Page consumablesPage = {.title = "食物、饮料与药品", .opened = openGroups, .keepsRows = true};
