#include "bodyguard/bodyguard.hpp"

#include "adult/adult.hpp"
#include "bodyguard/formation.hpp"
#include "common/arming.hpp"
#include "common/catalog_name.hpp"
#include "common/fight.hpp"
#include "common/fixed_list.hpp"
#include "common/open_place.hpp"
#include "common/people.hpp"
#include "common/saved_model.hpp"
#include "common/spawned.hpp"
#include "weapon/weapon.hpp"

using namespace ol;

namespace {

constexpr int32_t mostGuards = FormationOrders::most;

constexpr Weapon weapons[] = {
    Weapon::None,    Weapon::GirardiES9, Weapon::AdBPD90, Weapon::FortuneAndSonMoreland850,
    Weapon::Duke556, Weapon::KozlovKZ59, Weapon::AdBM350,
};
constexpr const char *weaponNames[] = {
    "无", "吉拉迪ES9", "AdB PD-90", "财富父子莫兰德 850", "杜克556", "科兹洛夫 KZ-59", "AdB M350", nullptr,
};
static_assert(count(weaponNames) == count(weapons) + 1, "one name for each weapon");

/* Whom they attack without being told. */
enum class Targets : int32_t { Enemies, PoliceToo, Everybody, Nobody };
constexpr const char *targetNames[] = {"我的敌人", "包括警察", "附近所有人", "无人", nullptr};

int32_t amount;
int32_t weapon;
int32_t targets;
bool invincible;
bool following;
bool attackTarget;
bool holdFire;
int32_t chaseDistance;
int32_t formation;
int32_t spacing;
const CatalogEntry *model; /* of new guards, or nullptr for one of the main characters */
uint32_t savedModel[2];
bool randomModels;
bool randomOutfits;
int32_t chosen; /* the guard to delete, from 1 */

Spawned<Person, mostGuards> guards;
int32_t wanted; /* still to come */
FormationOrders orders;
FormationOrders outsideOrders; /* for guards that the crew has no room for */
Arming arming;
float fightLeft; /* seconds, after the player shot */
bool isFighting;
Spawned<Person, mostGuards> attacking; /* those who were told to */

/* The number of the crew that somebody belongs to, or -1. */
int32_t crewOf(const Person &person) {
    constexpr int32_t none = -1;
    auto *const find = menu::addresses::crewMember.function<uintptr_t(uint32_t number)>();
    const uintptr_t object = person.object();
    const uintptr_t member = find && object ? find(memory::read<uint32_t>(object + values::entityId.get())) : 0;
    if (!member || memory::read<int32_t>(member + menu::values::crewMemberCrews.get()) <= 0) {
        return none;
    }
    return memory::read<uint8_t>(member + menu::values::crewMemberCrew.get());
}

/* --- New guards ------------------------------------------------------------------------------ */

void appeared(const Person &guard) {
    if (guard) {
        addGuard(guard);
        if (randomOutfits) {
            dressRandomly(guard);
        }
    } else {
        wanted = 0;
        showProblem("The bodyguard did not load. Try again.");
    }
}

uint64_t nextModel() {
    constexpr int32_t armedGroups = 3; /* the police, emergency services and gangs */
    if (randomModels) {
        return randomModel(peopleGroups[peopleGroup::police + randomBelow(armedGroups)]);
    }
    return model ? model->id : randomModel(peopleGroups[0]);
}

void spawnNext() {
    constexpr float nearest = 2.0F; /* metres */
    constexpr float farthest = 5.0F;
    const Player player = Player::current();
    const PersonRequest request = {
        .model = nextModel(),
        .position = openPlaceAround(player, nearest, farthest),
        .forward = player.forward(),
    };
    if (requestPerson(request, appeared)) {
        wanted--;
    }
}

/* --- What they do ---------------------------------------------------------------------------- */

bool mayShoot() {
    return !holdFire || fightLeft > 0.0F;
}

Person aimedPerson() {
    constexpr float reach = 150.0F;
    RayEnd aim;
    if (!attackTarget || !padInput().isHeld(buttons::l2) || !cameraRay(reach, aim)) {
        return {};
    }
    const Person person = aim.entity.asPerson();
    return guards.has(person) ? Person() : person;
}

bool isTarget(const Person &person) {
    switch (static_cast<Targets>(targets)) {
    case Targets::Enemies:
        return isEnemy(person);
    case Targets::PoliceToo:
        return isEnemy(person) || (groupOf(person) == PersonGroup::Police && person.isAlive());
    case Targets::Everybody:
        return person.isOut() && person.isAlive() && !person.isAnimal() && !guards.has(person) && !isFriend(person);
    case Targets::Nobody:
        break;
    }
    return false;
}

/* The same one until the fight is over, or else the nearest. */
Person nearestTarget() {
    constexpr float radius = 40.0F;
    static Person nearest;
    static float best;
    if (nearest && nearest.distanceTo(Player::current()) < radius && isTarget(nearest)) {
        return nearest;
    }
    nearest = {};
    best = radius;
    eachNear(EntityKind::Person, radius, [](const Entity &entity) {
        const Person person = entity.asPerson();
        const float distance = person.distanceTo(Player::current());
        if (distance < best && isTarget(person)) {
            nearest = person;
            best = distance;
        }
    });
    return nearest;
}

void forgetOrders() {
    orders.forget();
    outsideOrders.forget();
}

/* An order starts an attack from the beginning, so everybody gets it only once. Nobody in the player's crew obeys it:
 * they stay with the player. */
void attackOnce(const Person &guard, const Person &target) {
    if (target && !attacking.has(guard)) {
        natives::pedLeaveCrew.call(guard);
        guard.attack(target);
        attacking.add(guard);
    }
}

void endFight() {
    for (const Person &guard : guards) {
        if (following && !isInConvoy(guard)) {
            guard.followPlayer();
        }
    }
}

void think() {
    static Person target;
    const Person found = findTarget();
    if (found != target) {
        target = found;
        attacking.forgetAll();
    }
    attacking.forgetGone();
    if (isFighting != static_cast<bool>(found)) {
        isFighting = !isFighting;
        forgetOrders();
        if (!isFighting) {
            endFight();
        }
    }
    for (const Person &guard : guards) {
        if (isInConvoy(guard)) {
            if (!isDrivingInConvoy(guard)) {
                attackOnce(guard, target);
            }
        } else if (guard.distanceTo(Player::current()) > static_cast<float>(chaseDistance)) {
            guard.stop();
            forgetOrders();
            if (following && attacking.has(guard)) {
                guard.followPlayer();
            }
            attacking.forget(guard);
        } else {
            attackOnce(guard, target);
        }
    }
}

bool isAnyInConvoy() {
    // NOLINTNEXTLINE(readability-use-anyofallof): there is no standard library here
    for (const Person &guard : guards) {
        if (isInConvoy(guard)) {
            return true;
        }
    }
    return false;
}

/* The game leads its crew itself, but only has room for 19 people in one. */
void leadOutsiders() {
    constexpr float farAround = 4.0F; /* metres, to leave room for the crew */
    const int32_t crew = crewOf(Player::current());
    FixedList<Person, mostGuards> outsiders;
    for (const Person &guard : guards) {
        if (crewOf(guard) != crew) {
            outsiders.add(guard);
        }
    }
    outsideOrders.update(outsiders, Formation::Circle, farAround);
}

void walkAlong() {
    if (Player::current().vehicle() || isAnyInConvoy()) {
        forgetOrders();
        return;
    }
    orders.update(guards, static_cast<Formation>(formation), static_cast<float>(spacing));
    if (static_cast<Formation>(formation) == Formation::Loose) {
        leadOutsiders();
    } else {
        outsideOrders.forget();
    }
}

void frame() {
    constexpr uint32_t placeFrames = 15;
    constexpr uint32_t thinkFrames = 30;
    constexpr float fightSeconds = 10.0F;
    if (wanted > 0) {
        spawnNext();
    }
    if (isPlayerShooting()) {
        fightLeft = fightSeconds;
    } else if (fightLeft > 0.0F) {
        fightLeft -= frameSeconds();
    }
    guards.forgetGone();
    if (guards.isEmpty()) {
        return;
    }
    if (following && !isFighting && frameNumber() % placeFrames == 0) {
        walkAlong();
    }
    if (frameNumber() % thinkFrames == 0) {
        think();
    }
    if (arming.isDone()) {
        eachGuard([](const Person &guard) { guard.inventory().equip(guardWeapon()); });
        attacking.forgetAll(); /* without a gun they gave up */
    }
}

/* --- The page -------------------------------------------------------------------------------- */

void changeInvincible() {
    eachGuard([](const Person &guard) { guard.setInvincible(invincible); });
}

void changeFollowing() {
    forgetOrders();
    attacking.forgetAll();
    if (following) {
        eachGuard([](const Person &guard) { guard.followPlayer(); });
    } else {
        eachGuard([](const Person &guard) { guard.stopFollowing(); });
    }
}

void giveWeapon() {
    guards.forgetGone();
    if (guards.isEmpty() || guardWeapon() == Weapon::None) {
        showProblem("Choose a weapon and get a bodyguard first.");
    }
    eachGuard([](const Person &guard) { arming.give(guard, guardWeapon()); });
}

void reviveNear() {
    constexpr float radius = 5.0F;
    static bool any;
    any = false;
    eachNear(EntityKind::Person, radius, [](const Entity &entity) {
        const Person person = entity.asPerson();
        if (!person.isAlive()) {
            person.revive();
            any = true;
        }
    });
    if (!any) {
        showProblem("There is nobody dead next to you.");
    }
}

void deleteOne() {
    guards.forgetGone();
    if (!guards.remove(chosen - 1)) {
        showProblem("There is no bodyguard with that number.");
    }
}

void deleteAll() {
    wanted = 0;
    if (!guards.removeAll()) {
        showProblem("There are no bodyguards.");
    }
}

/* --- Others who follow the player ------------------------------------------------------------- */

constexpr int32_t mostCompanions = mostGuards + 20; /* with a whole crew of others */

/* The guards who follow and everybody else in the player's crew, but not who belongs to a mission. */
FixedList<Person, mostCompanions> companions() {
    constexpr float radius = 200.0F;
    static FixedList<Person, mostCompanions> found;
    static int32_t crew;
    found.clear();
    crew = crewOf(Player::current());
    if (crew < 0) {
        return found;
    }
    eachNear(EntityKind::Person, radius, [](const Entity &entity) {
        const Person person = entity.asPerson();
        const bool isGuard = guards.has(person) && (following || attacking.has(person) || crewOf(person) == crew);
        if (isGuard || (crewOf(person) == crew && !person.isFromMission())) {
            found.add(person);
        }
    });
    return found;
}

void sendAway() {
    const FixedList<Person, mostCompanions> people = companions();
    for (const Person &person : people) {
        person.stopFollowing();
        if (guards.has(person)) {
            person.setInvincible(false);
            guards.forget(person);
        }
        walkAround(person);
    }
    forgetOrders();
    if (people.isEmpty()) {
        showProblem("Nobody follows you.");
    }
}

void deleteCompanions() {
    const FixedList<Person, mostCompanions> people = companions();
    for (const Person &person : people) {
        person.remove();
    }
    if (people.isEmpty()) {
        showProblem("Nobody follows you.");
    }
}

/* Fills the free seats of the player's vehicle. */
void takeAlong() {
    static Vehicle vehicle;
    vehicle = Player::current().vehicle();
    guards.forgetGone();
    if (!vehicle || guards.isEmpty()) {
        showProblem("Get in a vehicle and get a bodyguard first.");
        return;
    }
    eachGuard([](const Person &guard) {
        const int32_t seatCount = vehicle.insideSeatCount() + seats::driver;
        for (int32_t seat = seats::passenger; seat < seatCount && guard.vehicle() != vehicle; seat++) {
            if (vehicle.isSeatFree(seat)) {
                guard.enter(vehicle, seat);
                return;
            }
        }
    });
}

void killAll() {
    eachGuard([](const Person &guard) { guard.kill(); });
    guards.forgetAll();
}

void reset() {
    model = entryIn(peopleGroups, modelAt(savedModel, 0));
    guards.forgetAll();
    wanted = 0;
    chosen = 1;
    fightLeft = 0.0F;
    isFighting = false;
    attacking.forgetAll();
    arming.forget();
    forgetOrders();
}

constexpr IntRange amountRange = {.min = 1, .max = mostGuards, .step = 1, .initial = 1};
constexpr IntRange chaseRange = {.min = 10, .max = 150, .step = 10, .initial = 60};
constexpr IntRange spacingRange = {.min = 1, .max = 8, .step = 1, .initial = 2};
constexpr IntRange chosenRange = {.min = 1, .max = mostGuards, .step = 1, .initial = 1};

LastUsed lastModels;

const Setting settings[] = {
    {"last_guards", lastModels.numbers()},
    {"guard_count", amount, amountRange},
    {"guard_chase", chaseDistance, chaseRange},
    {"guard_weapon", weapon, weaponNames, 1},
    {"guard_invincible", invincible, true},
    {"guard_attack", attackTarget, true},
    {"guard_follow", following, true},
    {"guard_hold_fire", holdFire, false},
    {"guard_formation", formation, formationNames, 0},
    {"guard_spacing", spacing, spacingRange},
    {"guard_targets", targets, targetNames, 0},
    {"guard_model", savedModel},
    {"guard_random_model", randomModels, false},
    {"guard_random_outfit", randomOutfits, false},
};

void chooseModel(const CatalogEntry &entry) {
    lastModels.add(entry);
    model = &entry;
    putModel(savedModel, 0, entry.id);
    randomModels = false;
    showHelp(personName(entry.id));
}

void writeModel(TextWriter &out) {
    out.append(model && !randomModels ? personName(model->id) : "Random");
}

extern Page modelPage;

void openModels(const Page & /*page*/) {
    static Catalog models;
    models = {.groups = peopleGroups, .choose = chooseModel, .lastUsed = &lastModels, .gameNameOf = guideNameOf};
    models.open(modelPage);
}

Page modelPage = {.title = "身份", .opened = openModels, .keepsRows = true};

constexpr const OffsetId *removeNeeds = needs<Entity::removeNeeds>;
constexpr auto companionNeeds = listOf<nearbyNeeds, menu::addresses::crewMember>;

constexpr Item followerItems[] = {
    Action("驱散所有人", sendAway)
        .needs(needs<companionNeeds, Person::followNeeds, menu::natives::pedWander>)
        .about("他们走开，又变回正常人了；不是那些有任务的人"),
    Action("移除所有跟随者", deleteCompanions)
        .foundBy("delete")
        .needs(needs<companionNeeds, Entity::removeNeeds>)
        .about("他们立刻就消失了；不是那些有任务的人"),
};

constexpr Item spawnGuardItems[] = {
    Action("招募保镖", [] { wanted = amount; })
        .foundBy("spawn")
        .needs(needs<personNeeds, fightNeeds, Person::followNeeds, natives::pedAccuracy>)
        .about("有多少就说多少；最多同时50个"),
    Number("数量", amount, amountRange).about("当你按“获取保镖”时会有多少人来"),
    Submenu("身份", modelPage)
        .shows(writeModel)
        .disabledWhile(randomModels, "Turn off \"Everyone different\" first")
        .about("新保镖的性格；当下面的行打开时不会"),
    Toggle("各不相同", randomModels)
        .foundBy("random model")
        .about("新的保镖是随机的：警察、紧急服务人员和帮派"),
    Toggle("随机服装", randomOutfits)
        .needs(needs<outfitNeeds>)
        .about("新保镖穿着其角色的任何日常服装"),
};

constexpr Item guardBehaviourItems[] = {
    Toggle("无敌", invincible)
        .onChange(changeInvincible)
        .needs(needs<Entity::invincibleNeeds>)
        .about("没有什么可以伤害你的保镖"),
    Toggle("跟随我", following)
        .onChange(changeFollowing)
        .needs(needs<Person::followNeeds>)
        .about("他们与你同行；否则他们会留在原地"),
    Choice("主动攻击", targets, targetNames)
        .needs(needs<fightNeeds, friendNeeds, nearbyNeeds>)
        .about("他们在不被告知的情况下在 40 m 范围内攻击谁"),
    Toggle("攻击我的目标", attackTarget)
        .needs(needs<fightNeeds, cameraRayNeeds>)
        .about("瞄准 L2 的人，他们也会攻击"),
    Toggle("等我开火后再开火", holdFire)
        .needs(needs<menu::natives::pedShooting>)
        .about("他们在您最后一次射击后 10 秒再次停止"),
    Number("保持在范围内", chaseDistance, chaseRange, " m")
        .about("当他们离你比这更远时他们就会回来"),
    Choice("队形", formation, formationNames).needs(needs<formationNeeds>).about("他们如何与你同行"),
    Number("彼此间距", spacing, spacingRange, " m")
        .partOf([] { return formation != 0; })
        .about("对于队形：他们彼此走多远"),
};

constexpr Item reviveItems[] = {
    Action("复活身边死者", reviveNear)
        .foundBy("ped")
        .needs(needs<Person::reviveNeeds, nearbyNeeds>)
        .about("5m内全部死亡"),
};

constexpr Item guardWeaponItems[] = {
    Choice("武器", weapon, weaponNames).about("对于新保镖；下面的行将其提供给您拥有的人"),
    Action("给保镖发武器", giveWeapon)
        .needs(needs<Inventory::weaponNeeds>)
        .about("他们获得上面选择的武器"),
};

constexpr Item removeGuardItems[] = {
    Number("哪个保镖", chosen, chosenRange).about("1 是你得到的第一个"),
    Action("移除这名保镖", deleteOne).foundBy("delete").needs(removeNeeds).about("上面那个号码的"),
    Action("移除所有保镖", deleteAll).foundBy("delete").needs(removeNeeds).about("他们立刻就消失了"),
    Action("杀死所有保镖", killAll)
        .needs(needs<Person::healthNeeds>)
        .about("他们倒地死了并留在那里"),
};

constexpr Item guardsInMyCarItems[] = {
    Action("让保镖上我的载具", takeAlong)
        .needs(needs<Person::enterNeeds, Vehicle::seatNeeds>)
        .about("他们立即占据空位"),
};

} // namespace

Weapon guardWeapon() {
    return weapons[weapon];
}

void eachGuard(void (*visit)(const Person &guard)) {
    guards.forgetGone();
    for (const Person &guard : guards) {
        visit(guard);
    }
}

void addGuard(const Person &person) {
    constexpr int32_t accuracy = 60;
    guards.add(person);
    if (following) {
        person.followPlayer();
    }
    makeBrave(person);
    person.setAccuracy(accuracy);
    person.setInvincible(invincible);
    arming.give(person, guardWeapon());
}

void callGuard(const Person &guard) {
    forgetOrders();
    attacking.forget(guard);
    if (following) {
        guard.followPlayer();
    }
}

Person findTarget() {
    if (!mayShoot()) {
        return {};
    }
    const Person aimed = aimedPerson();
    return aimed ? aimed : nearestTarget();
}

bool areGuardsFighting() {
    return isFighting;
}

const Feature bodyguardFeature = {
    .settings = settings,
    .init = reset,
    .frame = frame,
    .stop =
        [] {
            wanted = 0;
            guards.removeAll();
            return true;
        },
};

const Rows followerRows = followerItems;
const Rows spawnGuardRows = spawnGuardItems;
const Rows guardBehaviourRows = guardBehaviourItems;
const Rows reviveRows = reviveItems;
const Rows guardWeaponRows = guardWeaponItems;
const Rows removeGuardRows = removeGuardItems;
const Rows guardsInMyCarRows = guardsInMyCarItems;
