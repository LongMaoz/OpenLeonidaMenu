#include "animations/animations.hpp"

#include "adult/adult.hpp"
#include "animations/behaviour.hpp"
#include "animations/clip.hpp"
#include "animations/clips.hpp"
#include "animations/favourites.hpp"
#include "animations/paired.hpp"
#include "animations/people.hpp"
#include "who/who.hpp"

using namespace ol;

namespace {

bool loop;
int32_t blend;

Clip chosen;

/* What the menu shows about the first one of those whom the page is about. */
class NowPlaying {
  public:
    void stop() { progress_ = -1.0F; }

    /* Call it in every frame. */
    void update() {
        const Person person = who::first();
        const animated::Doing doing = animated::doingOf(person);
        if (person != person_ || doing != doing_) {
            person_ = person;
            doing_ = doing;
            stop();
        }
        const Clip &clip = doing.clip;
        const bool canAsk = clip && person && areKnown(needs<menu::natives::animationProgress>);
        const float progress = canAsk ? clip.progress(person) : 0.0F;
        if (progress > 0) {
            seenAt_ = frameNumber();
            progress_ = progress;
        } else if (frameNumber() - seenAt_ > patience) {
            stop();
        }
    }

    void write(TextWriter &out) const {
        if (doing_.thing) {
            out.append(doing_.thing);
        } else if (progress_ >= 0) {
            out.append(nameOf(doing_.clip), ", ", static_cast<int32_t>(progress_ * 100.0F), " %");
        } else {
            out.append("Nothing");
        }
    }

  private:
    static constexpr uint32_t patience = 10; /* frames, as it is at 0 between two rounds */

    Person person_;
    animated::Doing doing_;
    float progress_ = -1.0F;
    uint32_t seenAt_ = 0;
};

NowPlaying nowPlaying;

void start() {
    constexpr float blendSeconds[] = {0.25F, 0.5F, 1.0F};
    const List<const Person> people = animated::readyPeople({.clip = chosen});
    for (const Person &person : people) {
        chosen.play(person, blendSeconds[blend], loop);
    }
    if (people.size() == 0) {
        animated::explainNobody();
    }
}

ClipLoader loader(start);

void stop() {
    loader.cancel();
    nowPlaying.stop();
    animated::stopPeople();
}

void choose(const CatalogEntry &entry) {
    chosen = Clip::of(entry);
    animated::choosePeople();
    loader.load(chosen);
}

void reset() {
    loader.cancel();
    nowPlaying.stop();
    chosen = {};
    animated::forgetEverybody();
}

constexpr const char *blendNames[] = {"关闭", "平滑", "非常平滑", nullptr};

constexpr Setting settings[] = {
    {"animation_loop", loop, true},
    {"animation_blend", blend, blendNames, 1},
    {"favourite_clips", favouriteClips::numbers},
};

constexpr const OffsetId *playNeeds = needs<clipNeeds, natives::pedStopTasks, nearbyNeeds>;

constexpr Item favouriteItem =
    Action("添加/取消收藏", [] { favouriteClips::change(chosen); }).about("您上次播放的动画");

void openClips(const Page &page);

Page clipsPage = {.title = "舞蹈与动作", .opened = openClips, .keepsRows = true};

void openClips(const Page & /*page*/) {
    static Catalog clips;
    clips = {
        .groups = clipGroups,
        .choose = choose,
        .needs = playNeeds,
        .above = &favouriteItem,
    };
    clips.open(clipsPage);
}

void openFavourites(const Page &page);

Page favouritesPage = {.title = "我的收藏", .opened = openFavourites};

void openFavourites(const Page & /*page*/) {
    static CatalogEntry entries[favouriteClips::most];
    static CatalogGroup group;
    static Catalog favourites;
    const int32_t size = favouriteClips::size();
    for (int32_t i = 0; i < size; i++) {
        const Clip clip = favouriteClips::at(i);
        entries[i] = {.name = nameOf(clip), .id = clip.id()};
    }
    group.entries = {entries, size};
    favourites = {.groups = {&group, 1}, .choose = choose, .needs = playNeeds};
    favourites.openGroup(favouritesPage, 0);
    if (size == 0) {
        showProblem("You have no favourite animations yet.");
    }
}

constexpr Item animationItems[] = {
    who::forEverybody(Action("停止动作", stop)
                          .needs(needs<natives::pedStopTasks>)
                          .about("以上选择的人再次正常移动")),
    Info("正在播放", [](TextWriter &out) { nowPlaying.write(out); })
        .needs(needs<menu::natives::animationProgress>)
        .about("被选中的人做什么，能走多远"),
    who::forEverybody(Submenu("舞蹈与动作", clipsPage).about("游戏动画（按组）")),
    who::forEverybody(Submenu("可做动作", thingsToDoPage).about("抽烟、坐着、锻炼或工作，直到你停止为止")),
};

constexpr Item favouriteClipItems[] = {
    who::forEverybody(Submenu("我的收藏", favouritesPage).about("通过下面的“添加或移除为收藏夹”添加一项")),
};

constexpr Item clipOptionItems[] = {
    Toggle("重复", loop).foundBy("loop").about("一遍又一遍地播放动画，直到停止为止"),
    Choice("平滑起步", blend, blendNames).foundBy("blend").about("一个动作如何轻柔地过渡到下一个动作"),
    favouriteItem,
};

} // namespace

void stopClip() {
    stop();
}

void playClip(const CatalogEntry &entry) {
    choose(entry);
}

const Feature animationsFeature = {
    .settings = settings,
    .init = reset,
    .frame =
        [] {
            loader.update();
            animated::update();
            nowPlaying.update();
        },
    .stop =
        [] {
            loader.cancel();
            nowPlaying.stop();
            animated::stopEverybody();
            return true;
        },
};

const Rows animationRows = animationItems;
const Rows favouriteClipRows = favouriteClipItems;
const Rows clipOptionRows = clipOptionItems;
