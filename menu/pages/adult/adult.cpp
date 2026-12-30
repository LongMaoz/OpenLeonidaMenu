#include "adult/adult.hpp"

#include "animations/animations.hpp"
#include "animations/clip.hpp"
#include "animations/clips.hpp"
#include "bodyguard/bodyguard.hpp"
#include "common/fixed_list.hpp"
#include "misc/nearby_pick.hpp"

using namespace ol;

namespace {

/* --- Clothes --------------------------------------------------------------------------------- */

constexpr int32_t mostGarments = 48; /* on one person */
constexpr int32_t mostJobs = 64;
constexpr int32_t mostSaved = 2; /* clothes for putting back: only those of the two characters are kept */

struct Undressed {
    Person person;
    uint64_t model;
    FixedList<ClothesPiece, mostGarments> garments;
};

struct ClothesJob {
    Person person;
    bool dress;
    bool remember;
};

/* The game changes clothes one person at a time, and needs some frames for each. */
class ClothesChange {
  public:
    void strip(const Person &person, bool remember = true) { queue(person, false, remember); }

    /* Returns false when there are no clothes saved for them. */
    bool dress(const Person &person) {
        if (!savedFor(person)) {
            return false;
        }
        queue(person, true, false);
        return true;
    }

    void frame() {
        if (waiting_.isEmpty() || Clothes::isChanging()) {
            return;
        }
        const ClothesJob job = waiting_[0];
        waiting_.remove(0);
        const Person person = job.person;
        if (!person || !person.isAlive()) {
            return;
        }
        if (!job.dress) {
            if (job.remember) {
                remember(person);
            }
            if (!person.clothes().strip()) {
                showProblem("No ped was stripped");
            }
            return;
        }
        const Undressed *const saved = savedFor(person);
        if (saved && !person.clothes().change(saved->garments, {})) {
            showProblem("The game did not accept these clothes.");
        }
    }

    void forget() {
        waiting_.clear();
        saved_.clear();
    }

  private:
    Undressed *find(const Person &person) {
        for (Undressed &saved : saved_) {
            if (saved.person == person) {
                return &saved;
            }
        }
        return nullptr;
    }

    const Undressed *savedFor(const Person &person) const {
        const uint64_t model = person.model();
        for (const Undressed &saved : saved_) {
            if (saved.person == person && saved.model == model && !saved.garments.isEmpty()) {
                return &saved;
            }
        }
        return nullptr;
    }

    void queue(const Person &person, bool dress, bool remember) {
        if (!person || person.isAnimal()) {
            return;
        }
        for (const ClothesJob &job : waiting_) {
            if (job.person == person && job.dress == dress && job.remember == remember) {
                return;
            }
        }
        waiting_.add({.person = person, .dress = dress, .remember = remember});
    }

    void remember(const Person &person) {
        static ClothesPiece room[mostClothesOnPerson];
        const List<ClothesPiece> worn = person.clothes().garments(room);
        if (worn.size() == 0) {
            return; /* already naked: keep the clothes from before */
        }
        Undressed *saved = find(person);
        if (!saved) {
            if (saved_.isFull()) {
                saved_.remove(0);
            }
            saved_.add({.person = person});
            saved = &saved_[saved_.size() - 1];
        }
        saved->model = person.model();
        saved->garments.clear();
        for (const ClothesPiece &piece : worn) {
            if (!saved->garments.add(piece)) {
                break;
            }
        }
    }

    FixedList<ClothesJob, mostJobs> waiting_;
    FixedList<Undressed, mostSaved> saved_;
};

ClothesChange clothesChange;

void addToStrip(const Entity &entity) {
    if (entity.kind() == EntityKind::Person) {
        clothesChange.strip(entity.asPerson(), false);
    }
}

int32_t strippedGuards;

void addGuardToStrip(const Person &guard) {
    clothesChange.strip(guard, false);
    strippedGuards++;
}

void stripMe() {
    clothesChange.strip(Player::current());
}

void dressMe() {
    if (!clothesChange.dress(Player::current())) {
        showProblem("There are no clothes to put back.");
    }
}

void stripBodyguards() {
    strippedGuards = 0;
    eachGuard(addGuardToStrip);
    if (strippedGuards == 0) {
        showProblem("There are no bodyguards.");
    }
}

/* --- People nearby --------------------------------------------------------------------------- */

constinit NearbyPick pick(EntityKind::Person);

bool stripLoop;

void stripChosen() {
    pick.each(addToStrip);
}

void queueChosenForStripLoop() {
    const NearbyPick::Entities chosen = pick.chosen();
    for (const Entity &entity : chosen) {
        if (entity.kind() == EntityKind::Person) {
            clothesChange.strip(entity.asPerson(), false);
        }
    }
}

/* --- An animation on the people nearby ------------------------------------------------------- */

FixedList<Person, 32> twerkPeople;

constexpr Clip twerkClip = {.file = 0x2bab5202, .name = textKeyOf("base")};

void playTwerkLoaded();

ClipLoader twerkLoader(playTwerkLoaded);

void playTwerkLoaded() {
    for (const Person &person : twerkPeople) {
        if (person) {
            twerkClip.play(person, 0.25F, true);
        }
    }
}

void chooseTwerk() {
    twerkPeople.clear();
    const NearbyPick::Entities people = pick.chosen();
    for (const Entity &entity : people) {
        const Person person = entity.asPerson();
        if (person && person.isOut() && person.isAlive() && !person.vehicle() && !person.isAnimal()) {
            twerkPeople.add(person);
        }
    }
    if (twerkPeople.isEmpty()) {
        showProblem("There is nothing nearby to use this on.");
        return;
    }
    twerkLoader.load(twerkClip);
}

/* --- Pages ----------------------------------------------------------------------------------- */

constexpr Item playerItems[] = {
    Action("裸体", stripMe)
        .needs(needs<Clothes::needs>)
        .about("脱掉你所有的衣服；将它们放回下面的行中"),
    Action("穿回衣服", dressMe)
        .needs(needs<Clothes::needs>)
        .about("把你之前穿的衣服放回去"),
};

constexpr Item bodyguardItems[] = {
    Action("裸体", stripBodyguards)
        .needs(needs<Clothes::needs>)
        .about("脱掉你所有保镖的所有衣服"),
};

constexpr Item peopleItems[] = {
    nearbyPick::amountItem,
    nearbyPick::placeItem<pick>,
    nearbyPick::radiusItem,
    nearbyPick::who<pick>,
    Action("裸体", stripChosen)
        .needs(needs<nearbyPick::needed, Clothes::needs>)
        .about("脱掉被标记者或附近所有人的所有衣服"),
    Action("脱衣", stripChosen)
        .needs(needs<nearbyPick::needed, Clothes::needs>)
        .about("脱掉被标记者或附近所有人的所有衣服"),
    Toggle("持续脱衣", stripLoop)
        .onChange(queueChosenForStripLoop)
        .needs(needs<nearbyPick::needed, Clothes::needs>)
        .about("一次又一次地剥掉他们的衣服，让他们保持脱光的状态"),
    Action("电臀舞", chooseTwerk)
        .needs(needs<nearbyPick::needed, nearbyNeeds, clipNeeds>)
        .about("对标记的人或所有附近的人播放电臀舞动画"),
};

const Page peoplePage = {
    .title = "附近人物",
    .items = peopleItems,
    .opened = [](const Page & /*page*/) { pick.open(); },
};

/* --- Animations ------------------------------------------------------------------------------ */

constexpr Item stopItem = Action("停止动作", stopClip)
                              .needs(needs<natives::pedStopTasks>)
                              .about("停止舞蹈，让你再次动起来");

constexpr Item peopleItem = Submenu("附近人物", peoplePage).icon(icons::person);

void openAnimations(const Page & /*page*/) {
    static Catalog catalog;
    catalog = {
        .groups = adultClipGroups,
        .choose = playClip,
        .needs = needs<clipNeeds, natives::pedStopTasks, nearbyNeeds>,
        .above = &stopItem,
        .extra = {&peopleItem, 1},
    };
    catalog.open(adultAnimationsPage);
}

void frame() {
    clothesChange.frame();
    pick.update(peopleItems);
    twerkLoader.update();
    if (stripLoop && frameNumber() % 180 == 0) {
        queueChosenForStripLoop();
    }
}

void init() {
    clothesChange.forget();
    pick.forget();
    twerkPeople.clear();
    twerkLoader.cancel();
    stripLoop = false;
}

} // namespace

const Feature adultFeature = {.init = init, .frame = frame};

Page adultAnimationsPage = {.title = "成人", .opened = openAnimations};
const Page playerAdultPage = {.title = "成人", .items = playerItems};
const Page bodyguardAdultPage = {.title = "成人（保镖）", .items = bodyguardItems};
