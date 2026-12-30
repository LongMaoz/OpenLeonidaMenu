#include "misc/misc.hpp"

#include "common/map_mark.hpp"
#include "misc/mission_list.hpp"
#include "misc/mission_replay.hpp"
#include "teleport/teleport.hpp"

using namespace ol;

namespace {

struct StateInfo {
    const char *name = "";
    Icon icon;
    MissionState state = MissionState::Unknown;
};

/* In the order of the page. */
constexpr StateInfo states[] = {
    {.name = "Running", .icon = {.texture = icons::clock, .color = 0x4da6ff}, .state = MissionState::Running},
    {.name = "Available", .icon = {.texture = icons::star, .color = 0xffd24d}, .state = MissionState::Available},
    {.name = "Not offered now", .icon = {.texture = icons::starOutline}, .state = MissionState::Paused},
    {.name = "Done", .icon = {.texture = icons::check, .color = 0x5fd35f}, .state = MissionState::Done},
    {.name = "Locked", .icon = {.texture = icons::lock, .color = 0x9a9a9a}, .state = MissionState::Locked},
    {.name = "Not known", .icon = {.texture = icons::eye, .color = 0x9a9a9a}, .state = MissionState::Unknown},
};

const char *nameOf(MissionState state) {
    for (const StateInfo &info : states) {
        if (info.state == state) {
            return info.name;
        }
    }
    return "";
}

MissionList list; /* of the group that is open */
Mission chosen;
MapMark startMark;
MissionReplay replay;

void startReplay() {
    static SecondPress press;
    if (replay.isPending()) {
        showProblem("Put back the mission that is replayed now first.");
    } else if (press.confirms(
                   "It counts as not done until you finish it. Make a save of your own first, then press again.")) {
        replay.start(chosen.part);
    }
}

/* On foot, because many missions start inside a building. */
class WayToStart {
  public:
    void begin(const Vec3 &start) {
        constexpr int32_t atOnce = 16;
        start_ = start;
        frames_ = 0;
        isGoing_ = true;
        const Player player = Player::current();
        if (player.vehicle()) {
            menu::natives::pedLeaveVehicle.call(player, 0, atOnce);
        }
    }

    void update() {
        constexpr int32_t mostFrames = 60; /* to get out */
        if (isGoing_ && (!Player::current().vehicle() || ++frames_ > mostFrames)) {
            isGoing_ = false;
            teleportToMark(start_);
        }
    }

    void reset() { isGoing_ = false; }

  private:
    Vec3 start_;
    int32_t frames_ = 0;
    bool isGoing_ = false;
};

WayToStart wayToStart;

void goToStart() {
    Vec3 start;
    if (findStart(chosen.part, start)) {
        wayToStart.begin(start);
    } else {
        showProblem("The game has no place for the start of this mission.");
    }
}

void markStart() {
    Vec3 start;
    if (findStart(chosen.part, start)) {
        startMark.show(start);
        showHelp("任务起点已标在地图上。");
    } else {
        showProblem("The game has no place for the start of this mission.");
    }
}

void putBack() {
    static SecondPress press;
    if (!replay.isUndone() ||
        press.confirms("This marks it as done. Press again if this is the save you replay it in.")) {
        replay.putBack();
    }
}

constexpr Item missionItems[] = {
    Info("状态", [](TextWriter &out) { out.append(nameOf(readAgain(chosen.part).state())); })
        .needs(needs<missionNeeds>)
        .about("游戏现在是否提供此任务"),
    Info("剧情编号",
         [](TextWriter &out) {
             if (chosen.number > 0) {
                 out.append(chosen.number);
             } else {
                 out.append("none");
             }
         })
        .about("它在故事顺序中的位置"),
    Section("任务起点"),
    Action("前往任务起点", goToStart)
        .icon(icons::pin)
        .needs(needs<missionNeeds, Player::teleportNeeds, menu::natives::pedLeaveVehicle>)
        .about("您先下车"),
    Action("在地图上标记起点", markStart)
        .needs(needs<missionNeeds, mapMarkNeeds>)
        .about("然后就可以在地图上找到了"),
    Action("移除标记", [] { startMark.hide(); })
        .needs(needs<mapMarkNeeds>)
        .about("再次从地图上移除标记"),
    Section("重玩"),
    Action("再次提供", startReplay)
        .icon(icons::clock)
        .needs(needs<replayNeeds>)
        .about("测试：完成之前算作未完成；首先保存你自己的"),
};

Page missionPages[MissionList::most];
Item rows[MissionList::most + count(states)];
char headings[count(states)][32];

void openMission(const Page &page) {
    chosen = list.missions()[static_cast<int32_t>(&page - missionPages)];
}

/* One heading for each state, with its missions below it. */
List<const Item> writeRows() {
    const List<const Mission> missions = list.missions();
    int32_t used = 0;
    for (int32_t i = 0; i < count(states); i++) {
        const int32_t heading = used++;
        for (int32_t mission = 0; mission < missions.size(); mission++) {
            if (missions[mission].part.state() == states[i].state) {
                Page &page = missionPages[mission];
                page = {.title = missions[mission].title, .items = missionItems, .opened = openMission};
                rows[used++] = Submenu(page.title, page).icon(states[i].icon.texture, states[i].icon.color);
            }
        }
        const int32_t size = used - heading - 1;
        if (size == 0) {
            used--;
            continue;
        }
        TextWriter(headings[i]).append(states[i].name, " (", size, ")");
        rows[heading] = Section(headings[i]);
    }
    return {rows, used};
}

constexpr Item nothing[] = {Info("无", [](TextWriter &out) { out.append("known by the game"); })};

struct Group {
    const char *name;
    MissionKind kind;
    uint32_t icon;
};

constexpr Group groups[] = {
    {.name = "Story", .kind = MissionKind::Story, .icon = icons::star},
    {.name = "Contacts & strangers", .kind = MissionKind::Contacts, .icon = icons::people},
    {.name = "Races & challenges", .kind = MissionKind::Races, .icon = icons::raceFlag},
    {.name = "Activities", .kind = MissionKind::Activities, .icon = icons::golf},
};

Page groupPages[count(groups)];

void openGroup(const Page &page) {
    const auto index = static_cast<int32_t>(&page - groupPages);
    list.read(groups[index].kind);
    const List<const Item> items = writeRows();
    groupPages[index].items = items.size() > 0 ? items : List<const Item>(nothing);
}

template <int32_t index> constexpr Item groupItem() {
    return Submenu(groups[index].name, groupPages[index]).icon(groups[index].icon).needs(needs<missionNeeds>);
}

constexpr Item items[] = {
    groupItem<0>(),
    groupItem<1>(),
    groupItem<2>(),
    groupItem<3>(),
    Section("重玩"),
    Info("重玩任务", [](TextWriter &out) { replay.writeStatus(out); })
        .needs(needs<replayNeeds>)
        .about("选择上面已完成的任务来重玩它"),
    Action("恢复原状", putBack)
        .needs(needs<replayNeeds>)
        .about("重播结束，任务再次算作完成"),
    Section("帮助"),
    Toggle("显示按键提示", quickEventAssist)
        .foundBy("qte assist quick time event")
        .needs(needs<quickEventNeeds>)
        .about("当场景需要时按下按钮并移动操纵杆"),
};
static_assert(count(groups) == 4, "each group has its row");

void init() {
    wayToStart.reset();
    for (int32_t i = 0; i < count(groups); i++) {
        groupPages[i] = {.title = groups[i].name, .items = nothing, .opened = openGroup};
    }
}

constexpr Setting settings[] = {
    {"mission_replay", replay.saved()},
};

void frame() {
    wayToStart.update();
    if (areKnown(needs<replayNeeds>)) {
        replay.update();
    }
}

} // namespace

const Feature missionsFeature = {.settings = settings, .init = init, .frame = frame};

const Page missionsPage = {.title = "任务", .items = items};
