#include "misc/mission_replay.hpp"

using namespace ol;

namespace {

constexpr int32_t doneFlag = 7;

void switchScript(const MissionPart &part, bool on) {
    const ScriptId id = scriptOf(part);
    menu::natives::missionScriptSwitch.call(id.lo, id.hi, on);
}

/* Why the game could not offer it again, or nullptr. */
const char *reasonAgainst(const MissionPart &part) {
    if (!part.isDone()) {
        return "只有完成的任务才可以重玩。";
    }
    if (part.script == 0 || part.isHeldBack() || !part.isOpen()) {
        return "游戏阻碍了这一任务。";
    }
    if (part.isOffered) {
        return "游戏已经提供了这一功能。";
    }
    if (isAnyMissionRunning()) {
        return "先完成当前任务。";
    }
    return nullptr;
}

} // namespace

void MissionReplay::start(const MissionPart &part) {
    part_ = readAgain(part);
    if (const char *const reason = reasonAgainst(part_)) {
        showProblem(reason);
        return;
    }
    pending_[RecordField] = part_.record;
    pending_[UndoneField] = 0;
    hasRun_ = false;
    switchScript(part_, true);
    if (!readPart().isOffered) {
        forget();
        showProblem("游戏没有接受。");
        return;
    }
    menu::natives::missionFlagClear.call(part_.record, doneFlag);
    pending_[UndoneField] = readPart().isDone() ? 0 : 1;
    showHelp("游戏已重新提供该任务，请前往起点。");
}

void MissionReplay::putBack() {
    if (!isPending()) {
        showProblem("没有任务被重播。");
        return;
    }
    if (readPart().isRunning) {
        showProblem("先离开任务吧。");
        return;
    }
    if (!part_.isOpen()) {
        /* Another save was loaded, in which it was not reached yet. */
        forget();
        showProblem("游戏从此改变了这个任务。它保持原样。");
        return;
    }
    if (isUndone() && !part_.isDone()) {
        menu::natives::missionFlagSet.call(part_.record, doneFlag);
    }
    if (part_.isOffered) {
        switchScript(part_, false);
    }
    forget();
    showHelp("任务已恢复原状。");
}

/* One that was undone stays pending until it is done again, so that it can be put back. The game goes on offering it
 * then, until it is switched off. */
void MissionReplay::update() {
    constexpr uint32_t checkFrames = 30;
    if (!isPending() || frameNumber() % checkFrames != 0) {
        return;
    }
    const MissionPart &part = readPart();
    hasRun_ = hasRun_ || part.isRunning;
    if (part.isDone() && !part.isRunning && (isUndone() || !part.isOffered)) {
        if (part.isOffered) {
            switchScript(part, false);
        }
        if (hasRun_) {
            showHelp("重玩已结束。");
        }
        forget();
    }
}

void MissionReplay::writeStatus(TextWriter &out) {
    if (!isPending()) {
        out.append("none");
        return;
    }
    const MissionPart &part = readPart();
    if (part.isRunning) {
        out.append("running");
    } else if (part.isWaiting) {
        out.append("等待开始");
    } else {
        out.append("不是现在：其他时间或角色");
    }
}

/* The script is looked up once, also after the menu started again. */
const MissionPart &MissionReplay::readPart() {
    const bool isFound = part_.record == pending_[RecordField] && part_.script != 0;
    part_ = isFound ? readAgain(part_) : findPart(pending_[RecordField]);
    return part_;
}

void MissionReplay::forget() {
    pending_[RecordField] = 0;
    pending_[UndoneField] = 0;
    hasRun_ = false;
}
