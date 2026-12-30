#include "animations/clips.hpp"

using namespace ol;

namespace {

/* The clip that most files are about. */
constexpr uint32_t base = textKeyOf("base");

/* The file with something that people do of themselves. */
constexpr uint32_t scenario(const char *what, const char *phase = "base") {
    char file[96] = {};
    uint32_t length = 0;
    const char *const parts[] = {"ambient@scenarios@", what, "@average@", phase};
    for (const char *part : parts) {
        while (*part != '\0') {
            file[length++] = *part++;
        }
    }
    return textKeyOf(file);
}

constexpr uint64_t clip(uint32_t file, uint32_t name = base) {
    return (static_cast<uint64_t>(file) << 32U) | name;
}

constexpr CatalogEntry club[] = {
    {.name = "栏杆技术（男）", .id = clip(scenario("lean@railing@front@dance@techno@med@male_a"))},
    {.name = "酒吧摇滚（男）", .id = clip(0x4820dc7e)},
    {.name = "酒吧摇滚（女）", .id = clip(scenario("lean@bar@front@dance@rock@med@female_a"))},
    {.name = "酒吧、后背、饮料（男）", .id = clip(0x89d5a127)},
    {.name = "酒吧、背部、饮料（女）", .id = clip(0x2a153939)},
    {.name = "栏杆嘻哈（男）", .id = clip(scenario("lean@railing@front@dance@hiphop@med@male_a"))},
    {.name = "栏杆嘻哈（女）", .id = clip(scenario("lean@railing@front@dance@hiphop@med@female_a"))},
    {.name = "栏杆技术（女）", .id = clip(scenario("lean@railing@front@dance@techno@med@female_a"))},
    {.name = "栏杆，背部（男）", .id = clip(0xfbeec356)},
    {.name = "栏杆，背部（女）", .id = clip(0x4b480354)},
    {.name = "栏杆，侧面", .id = clip(0x925bdff0)},
    {.name = "DJ反应（男）", .id = clip(scenario("stand@dance@hiphop@med@male_a", "trans"), 0xe5009113)},
    {.name = "DJ反应（女）", .id = clip(scenario("stand@dance@hiphop@med@female_a", "trans"), 0xe5009113)},
    {.name = "歌曲反应（男）", .id = clip(scenario("stand@dance@hiphop@med@male_a", "trans"), 0x67d4419c)},
    {.name = "歌曲反应（女）", .id = clip(scenario("stand@dance@hiphop@med@female_a", "trans"), 0x67d4419c)},
    {.name = "舞者聊天", .id = clip(0xe22f888e, 0x56179f64)},
    {.name = "俱乐部空闲（杰森）", .id = clip(0xd76cb9f0, textKeyOf("idle_var_04"))},
};

constexpr CatalogEntry dances[] = {
    {.name = "技术（男）", .id = clip(scenario("stand@dance@techno@high@male_a"))},
    {.name = "嘻哈（男）", .id = clip(scenario("stand@dance@hiphop@high@male_a"))},
    {.name = "技术（女）", .id = clip(scenario("stand@dance@techno@high@female_a"))},
    {.name = "技术最大（男）", .id = clip(scenario("stand@dance@techno@max@male_a"))},
    {.name = "技术最大（女）", .id = clip(scenario("stand@dance@techno@max@female_a"))},
    {.name = "嘻哈（女）", .id = clip(scenario("stand@dance@hiphop@high@female_a"))},
    {.name = "嘻哈寒意（男）", .id = clip(scenario("stand@dance@hiphop@med@male_a"))},
    {.name = "嘻哈畏缩", .id = clip(scenario("stand@dance@hiphop@cringe@med@male_a"))},
    {.name = "拉丁语（女）", .id = clip(scenario("stand@dance@latin@high@female_a"))},
    {.name = "拉丁语（男）", .id = clip(scenario("stand@dance@latin@med@male_a"))},
    {.name = "摇滚（男）", .id = clip(scenario("stand@dance@rock@high@male_a"))},
    {.name = "摇滚（女）", .id = clip(scenario("stand@dance@rock@high@female_a"))},
    {.name = "洛克麦克斯（男）", .id = clip(scenario("stand@dance@rock@max@male_a"))},
    {.name = "摇滚最大，喝酒（男）", .id = clip(scenario("stand@dance@rock@drink@max@male_a"))},
    {.name = "醉酒（女）", .id = clip(scenario("stand@dance@drunk@med@female_a"))},
    {.name = "技术冷酷（男）", .id = clip(scenario("stand@dance@techno@med@male_a"))},
    {.name = "Techno Chill（女）", .id = clip(scenario("stand@dance@techno@med@female_a"))},
    {.name = "慢速科技（男）", .id = clip(scenario("stand@dance@techno@low@male_a"))},
    {.name = "慢速科技（女）", .id = clip(scenario("stand@dance@techno@low@female_a"))},
    {.name = "举起手来（男）", .id = clip(0xa50afacd)},
    {.name = "举起手来（女）", .id = clip(0x4e5a3be4)},
    {.name = "举手最多（男）", .id = clip(0xa724ca12)},
    {.name = "举起手来最大（女）", .id = clip(0xcabdcd60)},
    {.name = "技术畏缩", .id = clip(scenario("stand@dance@techno@cringe@high@male_a"))},
    {.name = "技术畏缩最大", .id = clip(scenario("stand@dance@techno@cringe@max@male_a"))},
    {.name = "嘻哈寒意（女）", .id = clip(scenario("stand@dance@hiphop@med@female_a"))},
    {.name = "嘻哈慢速（男）", .id = clip(scenario("stand@dance@hiphop@low@male_a"))},
    {.name = "嘻哈慢歌（女）", .id = clip(scenario("stand@dance@hiphop@low@female_a"))},
    {.name = "拉丁寒意（女）", .id = clip(scenario("stand@dance@latin@med@female_a"))},
    {.name = "拉丁慢速（男）", .id = clip(scenario("stand@dance@latin@low@male_a"))},
    {.name = "洛克麦克斯（女）", .id = clip(scenario("stand@dance@rock@max@female_a"))},
    {.name = "冰冷的岩石（男）", .id = clip(scenario("stand@dance@rock@med@male_a"))},
    {.name = "冰冷的岩石（女）", .id = clip(scenario("stand@dance@rock@med@female_a"))},
    {.name = "电子舞曲（杰森）", .id = clip(0x6aae4f1e, 0xf7752724)},
    {.name = "EDM 动作（杰森）", .id = clip(0x46ab3d0e, 0x662f3ea8)},
    {.name = "电子舞曲（露西亚）", .id = clip(0x5ac3d145, 0xf7752724)},
    {.name = "EDM 动作（露西娅）", .id = clip(0x584fd1be, 0x662f3ea8)},
    {.name = "嘻哈（杰森）", .id = clip(0x1f3d178f, 0xf7752724)},
    {.name = "嘻哈舞步（杰森）", .id = clip(0xd45e2d24, 0x662f3ea8)},
    {.name = "嘻哈（露西亚）", .id = clip(0xc4d6be75, 0xf7752724)},
    {.name = "嘻哈舞步（露西娅）", .id = clip(0x5f3d505d, 0x662f3ea8)},
    {.name = "鲍勃头 EDM (Jason)", .id = clip(0x34229811, 0x571eb65e)},
    {.name = "头鲍勃摇滚（杰森）", .id = clip(0x9fe334cc, 0x571eb65e)},
    {.name = "头鲍勃摇滚（露西娅）", .id = clip(0x47ec4e48, 0x48e873ac)},
};

constexpr CatalogEntry fun[] = {
    {.name = "俯卧撑", .id = clip(scenario("kneel@pushups@ground@male_a"))},
    {.name = "仰卧起坐", .id = clip(scenario("lying@ground@situps@male_a"))},
    {.name = "瑜伽", .id = clip(scenario("sit@ground@yoga@female_a"))},
    {.name = "幽思", .id = clip(scenario("sit@ground@meditate@male_a"))},
    {.name = "自拍", .id = clip(0xc8c1f464)},
    {.name = "喝醉了（呕吐）", .id = clip(scenario("kneel@vomit@drunk@male_a"))},
    {.name = "烟雾（栏杆）", .id = clip(scenario("lean@railing@front@smoke@male_a"))},
    {.name = "醉烟（栏杆）", .id = clip(scenario("lean@railing@front@drunk@smoke@male_a"))},
    {.name = "晒太阳", .id = clip(0xfd645e54)},
    {.name = "退缩", .id = clip(0x23c2361)},
    {.name = "音乐，欢快", .id = clip(0xecf929b6, 0x6535d91d)},
    {.name = "睡觉（杰森）", .id = clip(0x2a603263)},
    {.name = "睡觉（露西亚）", .id = clip(0x80300076)},
    {.name = "自拍（跪着）", .id = clip(0x957015ee)},
};

constexpr CatalogEntry gestures[] = {
    {.name = "欢呼", .id = clip(scenario("stand@cheer@drink@male_a"))},
    {.name = "谈话（男）", .id = clip(0xf7a1380e, 0x5480ca5c)},
    {.name = "谈话（女）", .id = clip(0xe29025e8, 0x11e811b7)},
    {.name = "生气（男）", .id = clip(0x68a40019, textKeyOf("aggro_con_punct_frontmid_lr_003"))},
    {.name = "生气（女）", .id = clip(0x68a04ae2, 0x4e4fd0a)},
    {.name = "生气", .id = clip(0x3af55c24, 0x2eaee3e2)},
    {.name = "Shocked", .id = clip(0x1b8737c5, 0xcc6ab7ae)},
    {.name = "凯伦大喊", .id = clip(0xab906998, 0x7b5430cf)},
    {.name = "欢呼（女）", .id = clip(scenario("stand@cheer@drink@female_a"))},
};

constexpr CatalogEntry party[] = {
    {.name = "摇滚、喝酒（男）", .id = clip(scenario("stand@dance@rock@drink@high@male_a"))},
    {.name = "摇滚、喝酒（女）", .id = clip(scenario("stand@dance@rock@drink@high@female_a"))},
    {.name = "摇滚最大，喝酒（女）", .id = clip(scenario("stand@dance@rock@drink@max@female_a"))},
    {.name = "拉丁语、饮料（女）", .id = clip(scenario("stand@dance@latin@drink@med@female_a"))},
    {.name = "嘻哈、喝酒（男）", .id = clip(scenario("stand@dance@hiphop@withproprhand@med@male_a"))},
    {.name = "嘻哈、喝酒（女）", .id = clip(scenario("stand@dance@hiphop@withproprhand@med@female_a"))},
    {.name = "嘻哈、烟熏（男）", .id = clip(scenario("stand@dance@hiphop@smoke@male_a"))},
    {.name = "嘻哈、烟雾（女）", .id = clip(scenario("stand@dance@hiphop@smoke@female_a"))},
    {.name = "拉丁语、电话（女）", .id = clip(scenario("stand@dance@latin@cellphone@low@female_a"))},
    {.name = "干杯，不喝酒（男）", .id = clip(scenario("stand@cheer@male_a"))},
    {.name = "干杯，不喝酒（女）", .id = clip(scenario("stand@cheer@female_a"))},
    {.name = "欢呼雀跃", .id = clip(0xbea52810, textKeyOf("idle_e"))},
    {.name = "加油，抽烟", .id = clip(scenario("stand@cheer@smoke@male_a"))},
    {.name = "吐司（小玻璃杯）", .id = clip(0xb79f2ded, textKeyOf("cheers"))},
    {.name = "啤酒杯", .id = clip(0x4bb8a96a, textKeyOf("action_ped_00"))},
};

constexpr CatalogEntry sexy[] = {
    {.name = "性感嘻哈", .id = clip(0xa59fbb61)},      {.name = "性感嘻哈最大", .id = clip(0x658f3f20)},
    {.name = "性感拉丁", .id = clip(0xc3f29f4f)},        {.name = "性感拉丁，举起手来", .id = clip(0x7c99ea8)},
    {.name = "性感摇滚最大", .id = clip(0xb9241c7)},      {.name = "性感科技最大", .id = clip(0xa0cd3626)},
    {.name = "性感科技", .id = clip(0x39b81ead)},       {.name = "等待A的舞者", .id = clip(0x3b33b1bf)},
    {.name = "等待B的舞者", .id = clip(0x82cdb9ed)},  {.name = "等待的舞者C", .id = clip(0x71b424e3)},
    {.name = "性感（栏杆）", .id = clip(0x839252ce)},    {.name = "性感嘻哈冷感", .id = clip(0x2c63d338)},
    {.name = "性感嘻哈慢", .id = clip(0xe84050a6)}, {.name = "性感嘻哈（男）", .id = clip(0xdee0968b)},
    {.name = "性感拉丁慢", .id = clip(0xa6b133e5)},   {.name = "性感拉丁（男）", .id = clip(0xed0c8b2a)},
    {.name = "性感摇滚", .id = clip(0x36ad24d3)},         {.name = "性感摇滚冷酷", .id = clip(0x381f284d)},
    {.name = "性感摇滚（男）", .id = clip(0x7c54e4a7)},  {.name = "性感摇滚max（男）", .id = clip(0xaaa41129)},
    {.name = "性感科技冷感", .id = clip(0x428d3fc2)}, {.name = "性感科技（男）", .id = clip(0xb65fd6bd)},
};

constexpr CatalogEntry stripClub[] = {
    {.name = "钢管舞（正面）", .id = clip(0x1af750ea)},
    {.name = "钢管舞（背面）", .id = clip(0x9e467f4b)},
    {.name = "极式外观（循环）", .id = clip(0x414e899b)},
    {.name = "极空闲（低）", .id = clip(0xca116c73)},
    {.name = "极怠速（中）", .id = clip(0x557f5607)},
    {.name = "极点进入", .id = clip(0xf2335cfa)},
    {.name = "脱料器空转 1", .id = clip(0xe2a2bec7)},
    {.name = "脱料器空转 2", .id = clip(0x52f24601)},
    {.name = "脱衣舞娘步行", .id = clip(0xbd687306)},
    {.name = "俱乐部舞蹈（杰森）", .id = clip(0x554619ef)},
    {.name = "俱乐部主席鲍勃（杰森）", .id = clip(0xbb1e00ad)},
    {.name = "俱乐部配对（杰森）", .id = clip(0xe4e2a902)},
    {.name = "钢管舞（正面）2", .id = clip(0x557f5607, 0x369043fc)},
    {.name = "钢管舞（背面）2", .id = clip(0x3d6f30c5, 0x369043fc)},
    {.name = "钢管套路A", .id = clip(0xf606b268, 0xcd04b0dc)},
    {.name = "钢管套路B", .id = clip(0xf606b268, 0x494d1756)},
    {.name = "钢管套路C", .id = clip(0x3dd61ed6, 0xd0941ef4)},
    {.name = "钢管套路 D", .id = clip(0x3dd61ed6, 0xfb3ed49a)},
    {.name = "钢管舞 E", .id = clip(0x66b95c0b, 0x30333683)},
    {.name = "钢管套路F", .id = clip(0x66b95c0b, 0x895e15b1)},
    {.name = "杆位VIP秀", .id = clip(0xc0c1305c, 0xd0a026a4)},
    {.name = "杆旋转", .id = clip(0xb59f6205, 0xba1f5aea)},
    {.name = "地板舞A", .id = clip(0x8154292, 0xec579eeb)},
    {.name = "地板舞A（低）", .id = clip(0x8154292, 0x38e03d2e)},
    {.name = "地板舞B", .id = clip(0x8154292, 0x8321f048)},
    {.name = "地板舞C（低）", .id = clip(0x8154292, 0x241ac660)},
    {.name = "笼舞A", .id = clip(0x19a0c51f, 0xe1efefcd)},
    {.name = "笼舞B", .id = clip(0x19a0c51f, 0xa5ac1547)},
    {.name = "笼舞C", .id = clip(0xb56a88b, 0xa98785a6)},
    {.name = "私人舞蹈", .id = clip(0xdb490a65, 0xc22389b)},
    {.name = "私人舞蹈扭臀", .id = clip(0xe5d16d9d, 0xb6ecd980)},
    {.name = "私人舞蹈挑逗", .id = clip(0xe5d16d9d, 0xb17d5d86)},
    {.name = "舞台表演（4.5分钟）", .id = clip(0x1d84f778, 0x615e042d)},
    {.name = "脱衣舞俱乐部搬迁（杰森）", .id = clip(0x2c9d7f43, 0x662f3ea8)},
};

constexpr CatalogEntry twerk[] = {
    {.name = "Twerk", .id = clip(0x2bab5202)},
    {.name = "电臀舞 2", .id = clip(0x6e5a327a)},
    {.name = "扭臀（舞台）", .id = clip(0xab3118e5)},
    {.name = "电臀舞（摊位）", .id = clip(0xcdd5d05c)},
    {.name = "扭臀（栏杆）", .id = clip(0x73e909b8)},
    {.name = "电臀舞（舞台）2", .id = clip(0x5cbb8a0d)},
    {.name = "电臀舞（展位）2", .id = clip(0x2e2d6f93)},
    {.name = "扭臀（栏杆）2", .id = clip(0xf0ae49f5)},
    {.name = "电臀舞动作 A", .id = clip(0xfd8a8c8d, 0x483be753)},
    {.name = "电臀舞动作 B", .id = clip(0xfd8a8c8d, 0xeb9fae18)},
    {.name = "电臀舞动作 C", .id = clip(0x4df70cd4, 0x369043fc)},
    {.name = "电臀舞动作D", .id = clip(0xffd974c1, 0x95b699b)},
    {.name = "电臀舞（舞台）动作", .id = clip(0xae8ade42, 0x483be753)},
    {.name = "Twerk（展位）移动", .id = clip(0xf3551da3, 0xeb9fae18)},
    {.name = "Twerk（栏杆）动作", .id = clip(0x256dd1b2, 0xeb9fae18)},
    {.name = "炫耀扭臀", .id = clip(0x7848d6a1, 0x3e476e49)},
    {.name = "炫耀扭臀（低）", .id = clip(0x7848d6a1, 0xeeb69f47)},
    {.name = "炫耀电臀舞（男）", .id = clip(0x7848d6a1, 0x4075c7f5)},
    {.name = "男扭臀（低）", .id = clip(0x7848d6a1, 0xe40fc06b)},
    {.name = "电臀舞挑逗", .id = clip(0xfb0ee537, 0xdfad277e)},
    {.name = "俱乐部电臀舞 A", .id = clip(0x7fa102d9, 0xce1df4a)},
    {.name = "俱乐部扭臀 B", .id = clip(0x7fa102d9, 0x1736f3f4)},
    {.name = "俱乐部电臀舞 C", .id = clip(0x7fa102d9, 0xcf73e46f)},
    {.name = "俱乐部电臀舞（男）", .id = clip(0x7fa102d9, 0x72f2bb8e)},
};

constexpr CatalogEntry privateDance[] = {
    {.name = "私人舞蹈", .id = clip(0xdb490a65, 0xc22389b)},
    {.name = "私人舞蹈扭臀", .id = clip(0xe5d16d9d, 0xb6ecd980)},
    {.name = "私人舞蹈挑逗", .id = clip(0xe5d16d9d, 0xb17d5d86)},
};
constexpr CatalogGroup adult[] = {
    {.name = "性感", .entries = sexy},
    {.name = "脱衣舞俱乐部", .entries = stripClub},
    {.name = "Twerk", .entries = twerk},
    {.name = "私人舞蹈", .entries = privateDance},
};

constexpr CatalogGroup all[] = {
    {.name = "俱乐部", .entries = club},         {.name = "舞蹈", .entries = dances}, {.name = "乐趣", .entries = fun},
    {.name = "手势", .entries = gestures}, {.name = "派对", .entries = party},
};

} // namespace

const List<const CatalogGroup> clipGroups = all;
const List<const CatalogGroup> adultClipGroups = adult;
