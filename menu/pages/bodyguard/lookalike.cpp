#include "bodyguard/lookalike.hpp"

using namespace ol;

void Lookalike::update() {
    constexpr uint32_t mostFrames = 300;
    if (waiting_.isEmpty()) {
        return;
    }
    if (!look_) {
        load();
    } else if (look_.isLoaded()) {
        for (const Person &person : waiting_) {
            if (person && person.isAlive()) {
                person.wear(look_);
            }
        }
        finish();
    } else if (frameNumber() - since_ > mostFrames) {
        showProblem("您的外观未加载。再试一次。");
        finish();
    }
}

void Lookalike::load() {
    list_ = PartList::open();
    if (list_) {
        list_.copyWorn(Player::current());
        look_ = list_.startLoading();
        since_ = frameNumber();
    }
    if (!look_) {
        showProblem("你的造型现在无法复制。");
        finish();
    }
}

void Lookalike::finish() {
    if (list_) {
        list_.close();
    }
    forget();
}
