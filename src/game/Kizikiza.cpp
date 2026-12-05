#include "game/Kizikiza.hpp"

#include "core/MathUtil.hpp"
#include "game/Tuning.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace alba {

using namespace tuning;

const char* stateName(KizState s) {
    switch (s) {
    case KizState::Follow:
        return "Follow";
    case KizState::Hunt:
        return "Hunt";
    case KizState::Eat:
        return "Eat";
    case KizState::Sleep:
        return "Sleep";
    }
    return "?";
}

Kizikiza::Kizikiza(Vec2 spawnCenter) : pos_(spawnCenter), prevPos_(spawnCenter) {}

void Kizikiza::enter(KizState s) {
    state_ = s;
    stateTime_ = 0.0f;
    chompTimer_ = 0.0f;
}

std::optional<Rect> Kizikiza::solidBox() const {
    if (state_ != KizState::Sleep) return std::nullopt;
    return body_.box;
}

bool Kizikiza::feed() {
    if (state_ == KizState::Sleep) return false;
    // Eating is interrupted: the half-eaten block stays (and stays solid).
    releasePending_ = targetId_ >= 0;
    enter(KizState::Sleep);
    sleep_.start(kKizSleepTime);
    body_ = Body{};
    body_.box = Rect{pos_.x - kKizBodyW * 0.5f, pos_.y - kKizBodyH * 0.5f, kKizBodyW, kKizBodyH};
    body_.vel = {0.0f, 0.0f};
    vel_ = {};
    return true;
}

void Kizikiza::shrink() {
    shrink_.start(kKizShrinkTime);
}

PaintBlock* Kizikiza::findBlock(std::vector<PaintBlock>& blocks, int id) const {
    // std::find_if + a lambda: "the first element for which this is true".
    auto it = std::find_if(blocks.begin(), blocks.end(),
                           [id](const PaintBlock& b) { return b.id == id; });
    return it == blocks.end() ? nullptr : &*it;
}

PaintBlock* Kizikiza::nearestHuntable(std::vector<PaintBlock>& blocks) const {
    PaintBlock* best = nullptr;
    float bestD = std::numeric_limits<float>::max();
    for (auto& b : blocks) {
        if (b.age < kKizHuntDelay || b.eaten >= 1.0f) continue;
        const float d = (b.rect.center() - pos_).lengthSq();
        if (d < bestD) {
            bestD = d;
            best = &b;
        }
    }
    return best;
}

void Kizikiza::releaseTarget(std::vector<PaintBlock>* blocks) {
    if (blocks && targetId_ >= 0)
        if (PaintBlock* b = findBlock(*blocks, targetId_)) b->beingEaten = false;
    targetId_ = -1;
}

void Kizikiza::update(float dt, const View& view, std::vector<GameEvent>& events) {
    prevPos_ = pos_;
    stateTime_ += dt;
    bobPhase_ += dt;
    if (releasePending_) {
        releaseTarget(view.blocks);
        releasePending_ = false;
    }

    if (shrink_.tick(dt)) { /* grew back: nothing else to do */
    }
    // Ease the visual size towards its goal (small when shrunk, smaller asleep).
    const float targetScale = shrink_.running() ? 0.5f : 1.0f;
    scale_ = damp(scale_, targetScale, 6.0f, dt);

    switch (state_) {
    case KizState::Follow:
        updateFollow(dt, view);
        break;
    case KizState::Hunt:
        updateHunt(dt, view);
        break;
    case KizState::Eat:
        updateEat(dt, view, events);
        break;
    case KizState::Sleep:
        updateSleep(dt, view, events);
        break;
    }
}

void Kizikiza::updateFollow(float dt, const View& view) {
    // Float behind and above Kato, with a gentle bob, and swing to the other
    // side when he turns around.
    const Vec2 target{view.katoCenter.x - static_cast<float>(view.katoFacing) * kKizFollowDX,
                      view.katoCenter.y + kKizFollowDY + std::sin(bobPhase_ * 2.2f) * 6.0f};
    const Vec2 before = pos_;
    pos_.x = damp(pos_.x, target.x, kKizFollowRate, dt);
    pos_.y = damp(pos_.y, target.y, kKizFollowRate, dt);
    vel_ = (pos_ - before) / dt;

    // Hungry? Only when full-size: a shrunken Kizikiza is too weak to hunt.
    if (!shrunk() && view.blocks) {
        if (PaintBlock* b = nearestHuntable(*view.blocks)) {
            targetId_ = b->id;
            enter(KizState::Hunt);
        }
    }
}

void Kizikiza::updateHunt(float dt, const View& view) {
    PaintBlock* b = view.blocks ? findBlock(*view.blocks, targetId_) : nullptr;
    if (!b || shrunk()) {
        releaseTarget(view.blocks);
        enter(KizState::Follow);
        return;
    }
    // Fly to the end of the block nearest to us.
    const float endX =
        pos_.x <= b->rect.center().x ? b->rect.left() + 10.0f : b->rect.right() - 10.0f;
    const Vec2 goal{endX, b->rect.top() - 18.0f};
    const Vec2 to = goal - pos_;
    const float dist = to.length();
    const float stepLen = kKizHuntSpeed * dt;
    if (dist <= stepLen + 2.0f) {
        pos_ = goal;
        vel_ = {};
        if (!b->beingEaten && b->eaten <= 0.0f) b->eatFromLeft = pos_.x <= b->rect.center().x;
        b->beingEaten = true;
        enter(KizState::Eat);
        return;
    }
    vel_ = to * (kKizHuntSpeed / dist);
    pos_ += vel_ * dt;
}

void Kizikiza::updateEat(float dt, const View& view, std::vector<GameEvent>& events) {
    PaintBlock* b = view.blocks ? findBlock(*view.blocks, targetId_) : nullptr;
    if (!b || shrunk()) {
        releaseTarget(view.blocks);
        enter(KizState::Follow);
        return;
    }
    b->beingEaten = true;
    b->eaten = std::min(1.0f, b->eaten + dt / kKizEatTime);
    // Hover over the bitten edge as it moves along the block.
    const Rect solid = b->solidRect();
    const float edgeX = b->eatFromLeft ? solid.left() + 10.0f : solid.right() - 10.0f;
    const Vec2 goal{edgeX, solid.top() - 18.0f};
    pos_.x = damp(pos_.x, goal.x, 14.0f, dt);
    pos_.y = damp(pos_.y, goal.y, 14.0f, dt);

    chompTimer_ -= dt;
    if (chompTimer_ <= 0.0f) {
        chompTimer_ = kKizChompInterval;
        events.push_back({EventType::Chomp, {edgeX, solid.top()}, b->eaten});
    }
    if (b->eaten >= 1.0f) {
        // The World removes fully eaten blocks after this update.
        targetId_ = -1;
        enter(KizState::Follow);
    }
}

void Kizikiza::updateSleep(float dt, const View& view, std::vector<GameEvent>& events) {
    // Heavy and asleep: a real physics body that falls and rests on things.
    if (view.solids) {
        body_.vel.y = std::min(body_.vel.y + kGravity * 1.3f * dt, kMaxFallSpeed);
        const Vec2 delta = Vec2{0.0f, body_.vel.y * dt} + view.groundCarry;
        moveAndCollide(body_, delta, *view.solids);
    }
    pos_ = body_.box.center();
    vel_ = body_.vel;

    const bool fellOut = body_.box.top() > view.levelBottom;
    if (sleep_.tick(dt) || fellOut) {
        sleep_.stop();
        enter(KizState::Follow);
        events.push_back({EventType::Woke, pos_, 0.0f});
    }
}

} // namespace alba

namespace alba {

void Kizikiza::placeBody(Vec2 center) {
    body_.box.x = center.x - body_.box.w * 0.5f;
    body_.box.y = center.y - body_.box.h * 0.5f;
    pos_ = prevPos_ = center;
}

} // namespace alba
