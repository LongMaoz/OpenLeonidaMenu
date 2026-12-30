#include "animations/favourites.hpp"

#include "animations/clips.hpp"

using namespace ol;

namespace favouriteClips {

uint32_t numbers[most * 2];

namespace {

void put(int32_t place, const Clip &clip) {
    const List<uint32_t> all = numbers;
    all[place * 2] = clip.file;
    all[(place * 2) + 1] = clip.name;
}

/* The place of a clip, or the size when it is not there. */
int32_t find(const Clip &clip) {
    int32_t place = 0;
    while (place < size() && at(place) != clip) {
        place++;
    }
    return place;
}

void remove(int32_t place) {
    const int32_t last = size() - 1;
    for (int32_t i = place; i < last; i++) {
        put(i, at(i + 1));
    }
    put(last, {});
}

} // namespace

Clip at(int32_t place) {
    const List<const uint32_t> all = numbers;
    return {.file = all[place * 2], .name = all[(place * 2) + 1]};
}

int32_t size() {
    int32_t used = 0;
    while (used < most && at(used)) {
        used++;
    }
    return used;
}

void change(const Clip &clip) {
    const int32_t place = find(clip);
    if (!clip) {
        showProblem("先播放一个动画。");
    } else if (place < size()) {
        remove(place);
        showHelp("已取消收藏。");
    } else if (place == most) {
        showProblem("没有空间容纳更多的最爱。");
    } else {
        put(place, clip);
        showHelp("已加入收藏。");
    }
}

} // namespace favouriteClips

const char *nameOf(const Clip &clip) {
    const List<const CatalogGroup> groups[] = {clipGroups, adultClipGroups};
    for (const List<const CatalogGroup> &list : groups) {
        for (const CatalogGroup &group : list) {
            for (const CatalogEntry &entry : group.entries) {
                if (Clip::of(entry) == clip) {
                    return entry.name;
                }
            }
        }
    }
    return "没有名字";
}
