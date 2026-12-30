#include "spooner/objects.hpp"

using namespace ol;

namespace {

constexpr CatalogEntry object(const char *name, const char *model) {
    return {.name = name, .id = hashOf(model)};
}

/* Name and model of objects to place. */

constexpr CatalogEntry ramps[] = {
    object("自行车坡道", "prop_am_bike_ramp_01a"),
    object("保龄球坡道", "prop_am_bowling_ramp_01a"),
    object("海运集装箱", "prop_am_container_01a"),
};

constexpr CatalogEntry explosives[] = {
    object("炸药桶", "prop_am_barrel_exp_01a"),
    object("爆炸性的杰瑞罐", "prop_am_jerrycan_exp_01a"),
    {.name = "爆炸南瓜", .id = 0xe76284a5dea5c857},
    object("爆炸西瓜", "prop_am_watermelon_exp_01a"),
    {.name = "生化桶", .id = 0xa547d832edf2e103},
};

constexpr CatalogEntry fun[] = {
    object("草坪火烈鸟", "prop_am_garden_ornament_flamingo_01a"),
    object("充气火烈鸟", "prop_am_inflatable_flamingo_01a"),
    object("充气鳄鱼", "prop_am_inflatable_alligator_01a"),
    {.name = "鳄鱼标本", .id = 0xa771f05517cd6fe8},
    object("充气冰块", "prop_am_excon_inflatable_icecube_01a"),
    object("小艇", "prop_am_inflatable_dinghy_01a"),
    object("沙滩球", "prop_am_beachball_01a"),
    object("保龄球", "prop_am_bowling_ball_01a"),
    object("炮弹", "prop_am_cannon_ball_01a"),
    object("冲浪板", "prop_am_surfboard_01a"),
    object("油炸圈饼", "prop_am_donut_01a"),
    object("颅骨", "prop_am_halloween_skull_01a"),
    object("巨型头骨", "prop_am_excon_halloween_skull_xl_01a"),
    object("鲨鱼下巴", "prop_am_shark_jaw_01a"),
    object("巨型轮胎", "prop_am_excon_oversizedtire_01a"),
    object("棺材", "prop_am_excon_coffin_01a"),
    object("花园侏儒", "prop_am_gnome_01a"),
    object("提基雕像", "prop_am_tikiman_01a"),
};

constexpr CatalogEntry street[] = {
    object("交通锥", "prop_am_roadcone_01a"),    object("移动厕所", "prop_am_toilet_portable_01a"),
    object("垃圾箱", "prop_am_dumpster_01a"),        object("购物车", "prop_am_cart_shopping_01a"),
    object("干草捆", "prop_am_haybale_01a"),         object("汽水机", "prop_am_vending_soda_01a"),
    object("ATM", "prop_am_atm_fleeca_01a"),           object("消防栓", "prop_am_firehydrant_01a"),
    object("邮箱", "prop_am_mailbox_01a"),          object("长椅", "prop_am_bench_01a"),
    object("路灯", "prop_am_streetlight_01a"),
};

constexpr CatalogEntry home[] = {
    object("洗手间", "prop_am_toilet_01c"), object("点唱机", "prop_am_jukebox_01a"),
    object("钢琴", "prop_am_piano_01a"),   object("架子鼓", "prop_am_drum_kit_01a"),
    object("沙发", "prop_am_sofa_01a_3s"),  object("TV", "prop_am_tv_01a"),
    object("烧烤架", "prop_am_bbq_01a"), object("轮椅", "prop_am_wheelchair_folded_01a"),
};

constexpr CatalogEntry valuables[] = {
    object("金条", "prop_am_excon_gold_bar_01a"),
    object("现金车", "prop_am_com_cash_trolley_01a"),
    {.name = "现金袋", .id = 0xd0eb066852f87a30},
    {.name = "行李袋", .id = 0xcc8b2ec5037e818d},
};

constexpr CatalogEntry towing[] = {
    {.name = "拖钩", .id = 0xc1d577a256c0db87},
    {.name = "拖车钩（大）", .id = 0xb6410b08dd393fe1},
    {.name = "拖钩（小）", .id = 0x874ee829afa7ec25},
    {.name = "拖车钩（特小）", .id = 0xb28d094657de7e73},
    {.name = "机场拖杆1", .id = 0x0d814d61636381d2},
    {.name = "机场拖杆2", .id = 0xcbd60d5438751751},
};

constexpr CatalogGroup all[] = {
    {.name = "坡道", .entries = ramps},   {.name = "炸药", .entries = explosives},
    {.name = "乐趣", .entries = fun},       {.name = "街道", .entries = street},
    {.name = "家", .entries = home},     {.name = "贵重物品", .entries = valuables},
    {.name = "拖带", .entries = towing},
};

} // namespace

const List<const CatalogGroup> objectGroups = all;
