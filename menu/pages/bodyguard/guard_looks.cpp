#include "bodyguard/bodyguard.hpp"
#include "common/lowest_is.hpp"

#include "bodyguard/formation.hpp"
#include "bodyguard/lookalike.hpp"
#include "common/entity_box.hpp"
#include "common/outfit_queue.hpp"
#include "self/outfits.hpp"
#include "weapon/weapon.hpp"

using namespace ol;

namespace {

/* --- Who it is about -------------------------------------------------------------------------- */

using People = FixedList<Person, FormationOrders::most>;

int32_t chosenGuard; /* 0 for all of them */

People chosenGuards() {
    static People all;
    all.clear();
    eachGuard([](const Person &guard) { all.add(guard); });
    if (chosenGuard == 0) {
        return all;
    }
    People one;
    if (chosenGuard <= all.size()) {
        one.add(all[chosenGuard - 1]);
    }
    return one;
}

void showNobody() {
    showProblem(chosenGuard == 0 ? "There are no bodyguards." : "There is no bodyguard with this number.");
}

/* Shows in the world who it is. */
void markChosen() {
    constexpr uint32_t color = 0xFFC83C;
    constexpr float line = 6.0F;
    for (const Person &guard : chosenGuards()) {
        ScreenBox box;
        if (findOnScreen(guard, box)) {
            drawOutline(box, color, line);
        }
    }
}

/* --- Clothes --------------------------------------------------------------------------------- */

/* The everyday clothes that the game has for a model. */
struct OutfitList {
    static constexpr int32_t most = 64;

    int32_t chosen = 0;
    const char *names[most + 1] = {"None"};
    uint32_t variants[most] = {}; /* 0 when there are none */

    void collect(uint64_t model) {
        *this = {};
        int32_t size = 0;
        for (const OutfitName &name : outfitNames) {
            if (size < most && isEverydayOutfit(name.name) && Outfit::exists(model, name.variant)) {
                names[size] = name.name;
                variants[size++] = name.variant;
            }
        }
    }

    [[nodiscard]] uint32_t variant() const { return variants[chosen]; }
};

OutfitList outfits;

/* The clothes of the first one count for all of them. */
void listOutfits() {
    const People guards = chosenGuards();
    outfits.collect(guards.isEmpty() ? 0 : guards[0].model());
}

OutfitQueue queue;

/* Everybody who is chosen. */
void dressChosen(uint32_t variant) {
    queue.clear();
    const People guards = chosenGuards();
    for (const Person &guard : guards) {
        queue.add(guard, variant);
    }
    if (guards.isEmpty()) {
        showNobody();
    }
}

void wearChosen() {
    if (outfits.variant() == 0) {
        showProblem("There are no other clothes for this one.");
    } else {
        dressChosen(outfits.variant());
    }
}

void dressLikeMe() {
    const People guards = chosenGuards();
    for (const Person &guard : guards) {
        if (!guard.isAnimal()) {
            dressLikePlayer(guard);
        }
    }
    if (guards.isEmpty()) {
        showNobody();
    }
}

/* --- Guns ------------------------------------------------------------------------------------ */

/* Gives the guards the weapon that the player holds. Its parts can go on only once it has arrived, and the game adds
 * them unused. */
class WeaponCopy {
  public:
    void start();

    void update() {
        constexpr uint32_t arrivalFrames = 30;
        if (step_ == Step::None || frameNumber() - since_ <= arrivalFrames) {
            return;
        }
        if (step_ == Step::Giving) {
            eachArmed(equip);
            step_ = Step::Fitting;
            since_ = frameNumber();
        } else {
            eachArmed([](const Person &guard, Weapon weapon) { guard.inventory().gun(weapon).useParts(); });
            step_ = Step::None;
        }
    }

    void forget() { *this = {}; }

  private:
    enum class Step : uint8_t { None, Giving, Fitting };

    void eachArmed(void (*visit)(const Person &guard, Weapon weapon)) const {
        for (const Person &guard : guards_) {
            if (guard && guard.isAlive() && guard.inventory().hasWeapon(weapon_)) {
                visit(guard, weapon_);
            }
        }
    }

    static void equip(const Person &guard, Weapon weapon) {
        static WeaponPart room[mostPartsOnGun];
        guard.inventory().equip(weapon);
        const Gun gun = guard.inventory().gun(weapon);
        const List<WeaponPart> parts = Player::current().inventory().gun(weapon).parts(room);
        if (gun && parts.size() > 0) {
            gun.fit(List<const WeaponPart>(parts.begin(), parts.size()));
        }
    }

    People guards_;
    Weapon weapon_ = Weapon::None;
    Step step_ = Step::None;
    uint32_t since_ = 0;
};

WeaponCopy weaponCopy;

void WeaponCopy::start() {
    forget();
    weapon_ = Player::current().inventory().currentWeapon();
    if (weapon_ == Weapon::None) {
        showProblem("Take a weapon in your hands first.");
        return;
    }
    guards_ = chosenGuards();
    for (const Person &guard : guards_) {
        if (!guard.isAnimal() && (guard.inventory().hasWeapon(weapon_) || guard.inventory().giveWeapon(weapon_))) {
            step_ = Step::Giving;
            since_ = frameNumber();
        }
    }
    if (step_ == Step::None) {
        showProblem("There is no bodyguard who can carry it.");
    }
}

/* --- Weapon Editor ----------------------------------------------------------------------------- */

/* What they hold, or else what they were given. */
int32_t collectGuns(List<OwnedGun> room) {
    int32_t used = 0;
    for (const Person &guard : chosenGuards()) {
        const Inventory inventory = guard.inventory();
        const Weapon held = inventory.currentWeapon();
        const Weapon weapon = inventory.gun(held) ? held : guardWeapon();
        if (used < room.size() && inventory.gun(weapon)) {
            room[used++] = {.owner = guard, .weapon = weapon};
        }
    }
    return used;
}

constexpr Item noGun[] = {Info("先给保镖配枪", nullptr)};

Page gunsPage = {
    .title = "他们的武器",
    .items = noGun,
    .opened =
        [](const Page & /*page*/) {
            OwnedGun first[1];
            if (collectGuns(first) == 0) {
                gunsPage.items = noGun;
            } else {
                editGuns(gunsPage, collectGuns);
            }
        },
};

/* --- The page -------------------------------------------------------------------------------- */

constexpr IntRange guardRange = {.min = 0, .max = FormationOrders::most, .step = 1, .initial = 0};

constexpr Item guardLookItems[] = {
    Number("哪个保镖", chosenGuard, guardRange)
        .shows(lowestIs<"All">)
        .onChange(listOutfits)
        .about("下面几行是关于谁的；黄色框显示您"),
    Choice("服装", outfits.chosen, outfits.names)
        .onConfirm(wearChosen)
        .needs(needs<outfitNeeds>)
        .about("×键把它放在他们身上"),
    Action("随机服装", [] { dressChosen(OutfitQueue::anyVariant); })
        .needs(needs<outfitNeeds>)
        .about("将其角色的任何衣服穿上"),
    Action("外观与我相同", dressLikeMe)
        .needs(needs<Lookalike::needs>)
        .about("把你的衣服和身体给他们；不适合动物"),
    Action("与我相同的武器", [] { weaponCopy.start(); })
        .needs(needs<Inventory::weaponNeeds, Gun::partNeeds>)
        .about("你手里的那个，有同样的附件"),
    Submenu("自定义他们的武器", gunsPage)
        .icon(icons::gun)
        .needs(needs<Inventory::weaponNeeds, Gun::partNeeds>)
        .about("他们携带的枪支的附件、迷彩和颜色"),
};

} // namespace

void dressRandomly(const Person &guard) {
    if (areKnown(needs<outfitNeeds>)) {
        queue.add(guard, OutfitQueue::anyVariant, true);
    }
}

const Rows guardLookRows = guardLookItems;

void listOutfits(const Page & /*page*/) {
    listOutfits();
}

const Feature guardLooksFeature = {
    .init =
        [] {
            queue.forget();
            weaponCopy.forget();
        },
    .frame =
        [] {
            const Item *const selected = selectedItem();
            if (selected && isOneOf(*selected, guardLookRows)) {
                markChosen();
            }
            queue.update();
            weaponCopy.update();
        },
};
