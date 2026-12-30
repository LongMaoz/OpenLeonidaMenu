#include "common/fixed_list.hpp"
#include "common/game_marks.hpp"
#include "teleport/teleport.hpp"

using namespace ol;

namespace {

int32_t seatChoice;
int32_t leastDistance;

constexpr const char *seatNames[] = {"司机", "乘客", nullptr};

int32_t wantedSeat() {
    return seatChoice == 0 ? seats::driver : seats::passenger;
}

/* The first one is any type, and the others are in the order of VehicleKind. */
constexpr const char *typeNames[] = {
    "任意",      "超级跑车",    "跑车",     "肌肉车",     "双门轿跑",   "轿车",   "紧凑型", "SUV",
    "皮卡",   "越野", "厢型车",        "摩托车", "自行车", "卡车",   "服务车辆", "紧急车辆",
    "军用车辆", "船只",     "直升机", "飞机",      "火车",   "拖车", nullptr,
};
static_assert(count(typeNames) == vehicleKinds + 2, "one name for each kind of vehicle");

int32_t typeChoice;

bool isWantedType(const Vehicle &vehicle) {
    if (typeChoice == 0) {
        return true;
    }
    const VehicleInfo *info = infoOf(static_cast<VehicleModel>(vehicle.model()));
    return info && static_cast<int32_t>(info->kind) == typeChoice - 1;
}

bool hasFreeSeat(const Vehicle &vehicle) {
    return wantedSeat() - seats::driver < vehicle.seatCount() && vehicle.isSeatFree(wantedSeat());
}

Vehicle findNearest() {
    const Player player = Player::current();
    const Vec3 center = player.position();
    const uintptr_t own = player.vehicle().object();
    const auto least = static_cast<float>(leastDistance);
    Vehicle nearest;
    float best = 0.0F;
    for (const uintptr_t object : EntityList(EntityKind::Vehicle)) {
        const float distance = center.distanceSquared(objectPosition(object));
        if (object == own || distance < least * least || (nearest && distance >= best)) {
            continue;
        }
        if (const Vehicle vehicle = Entity::of(object).asVehicle(); isWantedType(vehicle) && hasFreeSeat(vehicle)) {
            nearest = vehicle;
            best = distance;
        }
    }
    return nearest;
}

void enter(const Vehicle &vehicle, const char *otherwise) {
    if (vehicle) {
        Player::current().enter(vehicle, wantedSeat());
    } else {
        showProblem(otherwise);
    }
}

void enterNearest() {
    enter(findNearest(), "There is no vehicle near you.");
}

/* --- Personal vehicles ----------------------------------------------------------------------- */

constexpr int32_t mostPersonal = 16;
int32_t personalChoice;
const char *personalNames[mostPersonal + 2] = {"None", nullptr};

/* The game shows them on the map. Those far away are not in the world, so the player goes there first and gets in once
 * the vehicle is there. */
class PersonalVehicles {
  public:
    void collect() {
        const Vec3 center = Player::current().position();
        marks_.clear();
        for (const GameMark &mark : GameMarks()) {
            if (mark.style == markStyles::personalVehicle && !marks_.add(mark)) {
                break;
            }
        }
        for (int32_t i = 0; i < marks_.size(); i++) {
            TextWriter text(texts_[i]);
            text.append(i + 1, ": ", static_cast<int32_t>(center.distance(marks_[i].position)), " m");
            personalNames[i] = texts_[i];
        }
        personalNames[marks_.size()] = marks_.isEmpty() ? "None" : nullptr;
        personalNames[marks_.size() + 1] = nullptr;
        personalChoice = personalChoice < marks_.size() ? personalChoice : 0;
    }

    void go() {
        if (marks_.isEmpty()) {
            showProblem("The map shows no personal vehicle.");
            return;
        }
        const GameMark now = GameMarks().find(marks_[personalChoice].number);
        place_ = now ? now.position : marks_[personalChoice].position;
        if (enterThere()) {
            return;
        }
        constexpr Vec3 beside = {.x = 3.0F};
        isWaiting_ = teleportToMark(place_ + beside);
        waited_ = 0;
    }

    void update() {
        constexpr uint32_t patience = 150; /* frames */
        if (!isWaiting_ || Player::isTeleporting()) {
            return;
        }
        isWaiting_ = !enterThere() && ++waited_ < patience;
    }

    void reset() { isWaiting_ = false; }

  private:
    /* Returns false when it is not in the world yet. */
    [[nodiscard]] bool enterThere() const {
        constexpr float reach = 4.0F; /* metres */
        const Player player = Player::current();
        // NOLINTNEXTLINE(readability-use-anyofallof): there is no standard library here
        for (const uintptr_t object : EntityList(EntityKind::Vehicle)) {
            if (place_.distanceSquared(objectPosition(object)) > reach * reach) {
                continue;
            }
            const Vehicle vehicle = Entity::of(object).asVehicle();
            if (player.vehicle() == vehicle) {
                return true;
            }
            if (vehicle.isSeatFree(seats::driver)) {
                player.enter(vehicle, seats::driver);
                return true;
            }
        }
        return false;
    }

    FixedList<GameMark, mostPersonal> marks_;
    char texts_[mostPersonal][16] = {};
    Vec3 place_;
    uint32_t waited_ = 0;
    bool isWaiting_ = false;
};

PersonalVehicles personalVehicles;

void launch() {
    constexpr Vec3 up = {.z = 1.0F};
    constexpr float speed = 40.0F;
    Player::current().lastVehicle().push(up, speed);
}

constexpr IntRange distanceRange = {.min = 0, .max = 500, .step = 10, .initial = 0};

constexpr Setting settings[] = {
    {"teleport_seat", seatChoice, seatNames, 0},
    {"teleport_min_distance", leastDistance, distanceRange},
    {"teleport_vehicle_type", typeChoice, typeNames, 0},
};

constexpr Item items[] = {
    Choice("最近载具", seatChoice, seatNames)
        .onConfirm(enterNearest)
        .needs(needs<Person::enterNeeds, Vehicle::seatNeeds, nearbyNeeds>)
        .about("×键让你坐在这个座位上"),
    Choice("最近同类", typeChoice, typeNames)
        .onConfirm(enterNearest)
        .needs(needs<Person::enterNeeds, Vehicle::seatNeeds, nearbyNeeds>)
        .about("只有这种； Cross 会将您置于最近的位置"),
    Number("最小距离", leastDistance, distanceRange, " m")
        .about("上面两行跳过比这更近的载具"),
    Choice("上次使用的载具", seatChoice, seatNames)
        .onConfirm([] { enter(Player::current().lastVehicle(), "You have not used a vehicle yet."); })
        .needs(needs<Person::enterNeeds>)
        .about("×键让你坐在这个座位上"),
    Choice("个人载具", personalChoice, personalNames)
        .onConfirm([] { personalVehicles.go(); })
        .needs(needs<Person::enterNeeds, Vehicle::seatNeeds, nearbyNeeds, Player::teleportNeeds,
                     menu::addresses::mapMarks>)
        .about("地图显示的那些；×键带你到那里并把你放进去"),
    Action("将我的载具射向天空", launch)
        .needs(needs<Entity::velocityNeeds>)
        .about("你上次使用的载具直接飞上来"),
};

} // namespace

const Feature toVehiclesFeature = {
    .settings = settings,
    .init = [] { personalVehicles.reset(); },
    .frame = [] { personalVehicles.update(); },
};

const Page toVehiclesPage = {
    .title = "载具",
    .items = items,
    .opened = [](const Page & /*page*/) { personalVehicles.collect(); },
    .hasFixedRows = true,
};
