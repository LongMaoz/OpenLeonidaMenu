#include "core/feedback.hpp"

#include "core/notice.hpp"
#include "core/spawn.hpp"
#include "ol/angle.hpp"
#include "ol/clothes.hpp"
#include "ol/feedback.hpp"
#include "ol/game.hpp"
#include "ol/player.hpp"

namespace ol {

namespace {

constexpr uint32_t answerFrames = 150; /* paced ones, to answer a question */
constexpr float answerSeconds = 5.0F;  /* the same */
constexpr float doneSeconds = 1.2F;    /* that a check mark stays */

/* What happened in this frame, which may be before the menu knows which row was used. */
struct News {
    bool isProblem = false;
    bool isQuestion = false;
    bool isWorking = false;
};

News news;
bool wasUnderWay; /* some work, at the end of the last frame */

/* Something that was asked for and is not there yet. */
bool isWorkUnderWay() {
    return news.isWorking || isSpawning() || Clothes::isChanging() || Player::isTeleporting();
}

/* The row that was used last. */
class UsedRow {
  public:
    void use(const NavigationEvents &events);
    void update(float seconds);

    [[nodiscard]] bool isAt(const Page &page, int32_t row) const {
        return page_ == &page && row_ == row && page.items.contains(row) && sameText(label_, page.items[row].label());
    }

    [[nodiscard]] RowAnswer answer() const;

  private:
    enum class Step : uint8_t {
        None,
        Working, /* for a moment also when there is nothing to wait for, as a mark alone looks like a switch */
        Done,
        Changed, /* a value, which shows that by itself */
        Failed,
        Stopped, /* the value is at its end */
        Asked,
    };

    void goTo(Step step) {
        step_ = step;
        inStep_ = 0.0F;
    }

    void take(const News &now);
    [[nodiscard]] bool isOver() const;

    const Page *page_ = nullptr;
    int32_t row_ = 0;
    char label_[64] = {}; /* the page may have other rows by now */
    Step step_ = Step::None;
    float inStep_ = 0.0F; /* seconds */
    float age_ = 0.0F;    /* since it was used */
    float quiet_ = 0.0F;  /* since there was something to wait for */
    float flash_ = 0.0F;
    int32_t side_ = 0;
    bool wasWorking_ = false; /* on something else, when it was used */
};

void UsedRow::use(const NavigationEvents &events) {
    const bool isUsed = events.acted || events.changed || events.refused || events.stoppedAt != 0;
    if (!isUsed || !events.page) {
        return;
    }
    *this = {};
    page_ = events.page;
    row_ = events.row;
    if (page_->items.contains(row_)) {
        TextWriter(label_).append(page_->items[row_].label());
    }
    side_ = events.stoppedAt;
    wasWorking_ = wasUnderWay; /* the press itself may have started some by now */
    if (events.refused) {
        goTo(Step::Failed);
    } else if (events.acted) {
        flash_ = 1.0F;
        goTo(Step::Working);
    } else {
        goTo(events.stoppedAt != 0 ? Step::Stopped : Step::Changed);
    }
}

void UsedRow::take(const News &now) {
    constexpr float problemSeconds = 2.0F; /* after which a problem is about something else */
    if (step_ == Step::None) {
        return;
    }
    if (now.isProblem && (step_ == Step::Working || age_ < problemSeconds)) {
        goTo(Step::Failed);
    } else if (now.isQuestion) {
        goTo(Step::Asked);
    }
}

bool UsedRow::isOver() const {
    constexpr float longestWork = 20.0F;
    switch (step_) {
    case Step::Working:
        return inStep_ > longestWork;
    case Step::Done:
        return inStep_ > doneSeconds;
    case Step::Changed:
        return inStep_ > 2.0F;
    case Step::Failed:
        return inStep_ > 0.4F;
    case Step::Stopped:
        return inStep_ > 0.18F;
    case Step::Asked:
        return inStep_ > answerSeconds;
    default:
        return false;
    }
}

void UsedRow::update(float seconds) {
    constexpr float flashSeconds = 0.3F;
    constexpr float decideAfter = 0.12F; /* a feature may start its work a few frames after the press */
    constexpr float shortestWork = 0.45F;
    inStep_ += seconds;
    age_ += seconds;
    flash_ = clamp(flash_ - (seconds / flashSeconds), 0.0F, 1.0F);
    take(news);
    const bool isWorking = isWorkUnderWay() && !wasWorking_;
    wasWorking_ = wasWorking_ && isWorkUnderWay();
    quiet_ = isWorking ? 0.0F : quiet_ + seconds;
    if (step_ == Step::Working && inStep_ >= shortestWork && quiet_ >= decideAfter) {
        goTo(Step::Done);
    } else if (isOver()) {
        goTo(Step::None);
    }
}

RowAnswer UsedRow::answer() const {
    constexpr float swing = 9.0F;
    constexpr float push = 7.0F;
    constexpr float fadeSeconds = 0.3F;
    constexpr float turnsPerSecond = 1.5F;
    RowAnswer answer = {.flash = flash_};
    switch (step_) {
    case Step::Working:
        answer.mark = Mark::Working;
        answer.turn = inStep_ * turnsPerSecond * fullTurn;
        break;
    case Step::Done:
        answer.mark = Mark::Done;
        answer.markAlpha = clamp((doneSeconds - inStep_) / fadeSeconds, 0.0F, 1.0F);
        break;
    case Step::Failed:
        answer.shift = isOver() ? 0.0F : swing * sin(inStep_ * 11.0F * pi) * (1.0F - (inStep_ / 0.4F));
        break;
    case Step::Stopped:
        answer.shift = isOver() ? 0.0F : static_cast<float>(side_) * push * (1.0F - (inStep_ / 0.18F));
        break;
    case Step::Asked:
        answer.mark = Mark::Question;
        answer.timeLeft = clamp(1.0F - (inStep_ / answerSeconds), 0.0F, 1.0F);
        break;
    default:
        break;
    }
    return answer;
}

UsedRow used;

void explainRefusal(const Item &item) {
    if (!item.isAvailable()) {
        showProblemNotice("这个版本的游戏无法做到这一点");
    } else {
        showProblemNotice(item.disabledReason() ? item.disabledReason()
                                                : "这与现在打开的内容无关");
    }
}

} // namespace

void resetFeedback() {
    news = {};
    wasUnderWay = false;
    used = {};
}

void answerUse(const NavigationEvents &events) {
    used.use(events);
    if (events.refused) {
        explainRefusal(*events.refused);
    }
}

void updateFeedback(float seconds) {
    used.update(seconds);
    wasUnderWay = isWorkUnderWay();
    news = {};
}

bool isQuestionAsked() {
    return news.isQuestion;
}

RowAnswer answerOf(const Page &page, int32_t row) {
    return used.isAt(page, row) ? used.answer() : RowAnswer();
}

bool showProblem(const char *text) {
    news.isProblem = true;
    showProblemNotice(text);
    return currentNotice() != nullptr;
}

void showWorking() {
    news.isWorking = true;
}

bool SecondPress::confirms(const char *question, int32_t thing) {
    const uint32_t now = pacedFrames() + 1;
    if (askedAt_ != 0 && thing == askedFor_ && now - askedAt_ <= answerFrames) {
        askedAt_ = 0;
        return true;
    }
    askedAt_ = now;
    askedFor_ = thing;
    news.isQuestion = true;
    showHelp(question);
    return false;
}

} // namespace ol
