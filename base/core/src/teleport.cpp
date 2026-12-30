#include "core/teleport.hpp"

#include "ol/feedback.hpp"
#include "ol/game.hpp"
#include "ol/motion.hpp"
#include "ol/player.hpp"
#include "ol/vehicle.hpp"

namespace ol {

namespace {

constexpr float sceneRadius = 20.0F;
constexpr float sky = 1000.0F;       /* above everything, to look for the ground */
constexpr float highAbove = 100.0F;  /* no ground to wait for */
constexpr float aboveGround = 1.0F;  /* the middle of a person */
constexpr float floorReach = 3.0F;   /* how far below the position a floor may be */
constexpr uint32_t firstLook = 15;   /* frames, so that results from before do not count */
constexpr uint32_t mostFrames = 180; /* for the world to load */
constexpr uint32_t mostFloorFrames = 300;

/* The world only loads near the height that is asked for. While there is no ground, look for it at these too. */
constexpr float lowestGround = -100.0F;
constexpr float otherHeights[] = {200.0F, 400.0F, 0.0F};
constexpr uint32_t framesPerHeight = mostFloorFrames / (count(otherHeights) + 1);

/* Holds the player still while the world loads, and lets go at the target. */
class Teleport {
  public:
    bool start(const Vec3 &target, Arrival arrival) {
        const Player player = Player::current();
        const Vehicle vehicle = player.vehicle();
        if (isRunning_ || !player.handle()) {
            return false;
        }
        moved_ = vehicle.handle() ? Entity(vehicle) : Entity(player);
        origin_ = moved_.position();
        target_ = target;
        arrival_ = arrival;
        started_ = pacedFrames();
        isRunning_ = true;
        moved_.setFrozen(true);
        heightsTried_ = 0;
        if (arrival_ == Arrival::Ground && target_.z < lowestGround) {
            target_.z = 0.0F;
        }
        load();
        if (arrival_ == Arrival::OnFloor) {
            place();
        }
        return true;
    }

    bool startBack() { return hasLast_ && start(last_, Arrival::Exact); }

    void update() {
        const uint32_t waited = pacedFrames() - started_;
        if (!isRunning_ || waited < firstLook) {
            return;
        }
        if (arrival_ == Arrival::OnFloor) {
            waitForFloor(waited);
        } else {
            waitForGround(waited);
        }
    }

    void reset() {
        isRunning_ = false;
        hasLast_ = false;
    }

    void stop() {
        if (isRunning_) {
            target_ = origin_;
            finish();
        }
    }

    [[nodiscard]] bool isRunning() const { return isRunning_; }

    /* A frozen player still falls on firmware 14.42, and some seconds of that kill. */
    void stopFall() const {
        if (isRunning_ && natives::entitySetVelocity.isKnown()) {
            moved_.setVelocity({});
        }
    }

  private:
    void waitForFloor(uint32_t waited) {
        float height = 0.0F;
        if (surfaceBelow(target_, height) && height > target_.z - floorReach) {
            arrive();
        } else if (waited > mostFloorFrames) {
            goBack();
        }
    }

    void waitForGround(uint32_t waited) {
        float height = 0.0F;
        if (surfaceBelow({.x = target_.x, .y = target_.y, .z = sky}, height)) {
            if (arrival_ == Arrival::Ground) {
                target_.z = height + aboveGround;
            }
            arrive();
        } else if (arrival_ == Arrival::Ground) {
            lookElsewhere(waited);
        } else if (waited > mostFrames || target_.z > origin_.z + highAbove) {
            arrive();
        }
    }

    void lookElsewhere(uint32_t waited) {
        if (waited > mostFloorFrames) {
            goBack();
        } else if (heightsTried_ < count(otherHeights) &&
                   waited >= framesPerHeight * static_cast<uint32_t>(heightsTried_ + 1)) {
            target_.z = List<const float>(otherHeights)[heightsTried_++];
            load();
        }
    }

    void load() const {
        natives::sceneFocus.call(target_, 0, 0);
        natives::sceneLoad.call(target_, sceneRadius, 1);
    }

    void place() const { natives::entitySetPosition.call(moved_, target_, 0.0F, 0, 0, 0, 0); }

    void arrive() {
        last_ = origin_;
        hasLast_ = true;
        finish();
    }

    void goBack() {
        target_ = origin_;
        finish();
        showProblem("那里没有什么可以站立的。");
    }

    void finish() {
        place();
        stopFall();
        moved_.setFrozen(false);
        natives::sceneStop.call();
        natives::focusClear.call();
        isRunning_ = false;
    }

    bool isRunning_ = false;
    bool hasLast_ = false;
    Arrival arrival_ = Arrival::Exact;
    uint32_t started_ = 0;
    int32_t heightsTried_ = 0;
    Entity moved_; /* the player or their vehicle */
    Vec3 origin_;
    Vec3 target_;
    Vec3 last_; /* where the last one that arrived started */
};

Teleport teleporter;

} // namespace

bool Player::teleport(const Vec3 &position, Arrival arrival) {
    return teleporter.start(position, arrival);
}

bool Player::teleportBack() {
    return teleporter.startBack();
}

bool Player::isTeleporting() {
    return teleporter.isRunning();
}

void updateTeleport() {
    teleporter.stopFall();
    teleporter.update();
}

void resetTeleport() {
    teleporter.reset();
}

void stopTeleport() {
    teleporter.stop();
}

} // namespace ol
