#include "animations/behaviour.hpp"

#include "animations/people.hpp"
#include "bodyguard/bodyguard.hpp"

using namespace ol;

namespace {

/* --- Things to do ---------------------------------------------------------------------------- */

constexpr CatalogEntry thing(const char *name, const char *gameName) {
    return {.name = name, .id = textKeyOf(gameName)};
}

constexpr CatalogEntry standing[] = {
    thing("等待", "stand_wait"),
    thing("Smoke", "stand_smoke"),
    thing("抽烟斗", "stand_smoke_pipe"),
    thing("喝", "stand_drink"),
    thing("喝酒，喝醉了", "stand_drink_drunk"),
    thing("欢呼", "stand_cheer"),
    thing("喝一杯欢呼", "stand_cheer_drink"),
    thing("读一本杂志", "stand_read_magazine"),
    thing("使用平板电脑", "stand_tablet"),
    thing("写在笔记本上", "stand_write_notebook"),
    thing("通过双筒望远镜看", "stand_binoculars"),
    thing("来一张自拍照", "stand_mirror_selfie"),
    thing("看看商店橱窗", "stand_browse_window"),
    thing("鱼", "stand_fishing"),
};

constexpr CatalogEntry leaning[] = {
    thing("在墙上", "lean_wall_back"),
    thing("靠在墙上抽烟", "lean_wall_back_smoke"),
    thing("靠墙喝酒", "lean_wall_back_drink"),
    thing("在栏杆上", "lean_railing"),
    thing("越过栏杆", "lean_railing_front"),
    thing("越过栏杆吸烟", "lean_railing_front_smoke"),
    thing("越过栏杆，喝酒", "lean_railing_front_drink"),
    thing("在柜台上", "lean_counter"),
    thing("在柜台上发短信", "lean_counter_texting"),
};

constexpr CatalogEntry sitting[] = {
    thing("坐在地上", "sit_ground"),
    thing("坐下来抽烟", "sit_ground_smoke"),
    thing("坐下来喝酒", "sit_ground_drink"),
    thing("坐下来看书", "sit_ground_read_book"),
    thing("坐着，无聊", "sit_ground_bored"),
    thing("坐在路边", "sit_curb"),
    thing("坐在台阶上", "sit_steps"),
    thing("坐在壁架上", "sit_ledge"),
    thing("壁架上的鱼", "sit_ledge_fishing"),
    thing("蹲", "squat_ground"),
    thing("睡在地上", "lying_ground_homeless"),
};

constexpr CatalogEntry exercise[] = {
    thing("拉紧", "stand_stretch"),       thing("伸展双臂", "stand_stretch_arms"),
    thing("深蹲", "stand_squats"),         thing("俯卧撑", "kneel_pushups_ground"),
    thing("仰卧起坐", "lying_ground_situps"), thing("板", "lying_plank"),
    thing("瑜伽", "sit_ground_yoga"),
};

constexpr CatalogEntry work[] = {
    thing("站岗", "stand_police_guard"),
    thing("拿着步枪站岗", "stand_guard_rifle"),
    thing("墙上的锤子", "stand_hammer_wall"),
    thing("地上有锤子", "kneel_hammer_ground"),
    thing("在墙上钻孔", "stand_drill_wall"),
    thing("焊接", "kneel_weld_ground"),
    thing("拍照", "kneel_photograph"),
    thing("看地上的东西", "kneel_inspect_ground"),
    thing("清洁窗户", "stand_clean_window"),
    thing("拖地", "stand_mop_floor"),
    thing("耙", "stand_rake"),
    thing("吹树叶", "stand_leafblower"),
    thing("给草坪浇水", "stand_hose_lawn"),
    thing("拔掉杂草", "kneel_weed"),
};

constexpr CatalogGroup thingsToDo[] = {
    {.name = "常设", .entries = standing},
    {.name = "倾斜", .entries = leaning},
    {.name = "坐着和躺着", .entries = sitting},
    {.name = "锻炼", .entries = exercise},
    {.name = "工作", .entries = work},
};

void doThing(const CatalogEntry &entry) {
    constexpr int32_t untilStopped = -1;
    constexpr float anyTime = -1.0F;
    animated::choosePeople();
    const List<const Person> people = animated::readyPeople({.thing = entry.name});
    for (const Person &person : people) {
        menu::natives::pedDo.call(person, static_cast<uint32_t>(entry.id), untilStopped, 1, 0, anyTime, 0);
    }
    if (people.size() == 0) {
        animated::explainNobody();
    }
}

void openThings(const Page & /*page*/) {
    static Catalog catalog;
    static constexpr Item stop = Action("停止", animated::stopPeople)
                                     .needs(needs<natives::pedStopTasks>)
                                     .about("你选择的那些人再次正常移动");
    catalog = {
        .groups = thingsToDo,
        .choose = doThing,
        .needs = needs<menu::natives::pedDo, natives::pedStopTasks, nearbyNeeds>,
        .above = &stop,
    };
    catalog.open(thingsToDoPage);
}

/* --- Face and walk --------------------------------------------------------------------------- */

constexpr const char *faceNames[] = {
    "普通",  "愤怒",    "暴怒", "焦躁", "焦虑", "勇敢", "好奇",   "兴奋",
    "紧张", "恐慌", "悲伤",     "害怕",   "震惊", "疲惫", "精疲力竭", nullptr,
};
constexpr uint32_t faces[] = {
    textKeyOf("default_angry"),   textKeyOf("default_furious"),   textKeyOf("default_agitated"),
    textKeyOf("default_anxious"), textKeyOf("default_brave"),     textKeyOf("default_curious"),
    textKeyOf("default_excited"), textKeyOf("default_nervous"),   textKeyOf("default_panic"),
    textKeyOf("default_sad"),     textKeyOf("default_scared"),    textKeyOf("default_shocked"),
    textKeyOf("default_tired"),   textKeyOf("default_exhausted"),
};
static_assert(count(faceNames) == count(faces) + 2, "one name for each face");

constexpr const char *walkNames[] = {"普通", "慢速僵尸", "快速僵尸", nullptr};
constexpr uint32_t walks[] = {0, 0xb4de951e, 0x49ffcfdb};
static_assert(count(walkNames) == count(walks) + 1, "one name for each walk");

int32_t face;
int32_t walk;
bool guardsToo;
bool isReadyToFight;

void setFace(const Person &person, int32_t chosen) {
    constexpr int32_t untilCleared = -1;
    constexpr int32_t strongest = 4;
    if (chosen == 0) {
        menu::natives::pedClearMood.call(person);
    } else {
        menu::natives::pedMood.call(person, faces[chosen - 1], Handle{}, untilCleared, strongest);
    }
}

void setWalk(const Person &person, int32_t chosen) {
    menu::natives::pedWalkStyle.call(person, walks[chosen]);
}

/* A choice for the player and maybe the guards. The game forgets it now and then, so it is repeated. */
class Look {
  public:
    using Set = void (*)(const Person &person, int32_t chosen);

    constexpr Look(const int32_t &chosen, Set set) : chosen_(chosen), set_(set) {}

    void update(const Player &player) {
        constexpr uint32_t repeatFrames = 120;
        if (player_ && player_ != player) {
            set_(player_, 0);
        }
        const bool onGuards = guardsToo && chosen_ != 0;
        const bool isNew = applied_ != chosen_ || onGuards_ != onGuards || player_ != player;
        if (!isNew && (chosen_ == 0 || frameNumber() % repeatFrames != 0)) {
            return;
        }
        if (applied_ != 0 || chosen_ != 0) {
            put(player, chosen_);
        }
        if (onGuards_ || onGuards) {
            onEachGuard(onGuards ? chosen_ : 0);
        }
        player_ = player;
        applied_ = chosen_;
        onGuards_ = onGuards;
    }

  private:
    void put(const Person &person, int32_t chosen) const {
        if (person.isAlive() && !person.isAnimal()) {
            set_(person, chosen);
        }
    }

    void onEachGuard(int32_t chosen) const {
        static const Look *look;
        static int32_t wanted;
        look = this;
        wanted = chosen;
        eachGuard([](const Person &guard) { look->put(guard, wanted); });
    }

    const int32_t &chosen_;
    Set set_;
    int32_t applied_ = 0;
    bool onGuards_ = false;
    Player player_;
};

Look faceLook(face, setFace);
Look walkLook(walk, setWalk);

EntitySwitch fightStance(isReadyToFight, [](const Entity &player, bool on) {
    constexpr int32_t whileItLasts = -1;
    menu::natives::pedFightStance.call(player, on ? 1 : 0, whileItLasts);
});

void frame() {
    const Player player = Player::current();
    if (!player) {
        return;
    }
    faceLook.update(player);
    walkLook.update(player);
    fightStance.update(player);
}

constexpr Setting settings[] = {
    {"face", face, faceNames, 0},
    {"walk", walk, walkNames, 0},
    {"face_guards", guardsToo, false},
    {"fight_stance", isReadyToFight, false},
};

constexpr Item items[] = {
    Choice("表情", face, faceNames)
        .needs(needs<menu::natives::pedMood, menu::natives::pedClearMood>)
        .about("你的心情可以从你的脸上看到"),
    Choice("行走", walk, walkNames).needs(needs<menu::natives::pedWalkStyle>).about("你走路的方式"),
    Toggle("包括我的保镖", guardsToo).about("他们有相同的面孔和走路方式"),
    Toggle("准备战斗", isReadyToFight)
        .needs(needs<menu::natives::pedFightStance>)
        .about("你高举拳头站着"),
};

} // namespace

Page thingsToDoPage = {.title = "可做动作", .opened = openThings, .keepsRows = true};
const Page facePage = {.title = "表情与走路", .items = items};
const Feature behaviourFeature = {.settings = settings, .frame = frame};
