// =============================================================================
//  game/Kizikiza.hpp — the shadow creature's brain: a finite state machine.
//
//               block aged >= 0.7 s                reached block
//     ┌────────┐ ─────────────────────▶ ┌──────┐ ─────────────▶ ┌─────┐
//     │ Follow │                        │ Hunt │                │ Eat │
//     └────────┘ ◀──── block gone ───── └──────┘                └─────┘
//         ▲  ▲                                                     │
//         │  └──────────────── block fully eaten (1.6 s) ──────────┘
//         │
//         │ sleep timer ends (14 s)        Kato feeds a ffene (any state)
//     ┌───────┐ ◀──────────────────────────────────────────────────────
//     │ Sleep │   heavy + solid: falls under gravity, Kato can stand on it
//     └───────┘
//
//  Extra: shrink() (a friend's kindness) makes Kizikiza small for 16 s.
//  While small it is too weak to hunt, so painted blocks are safe.
//
//  C++ concepts: `enum class` for the states, a `switch` per state, and a
//  class that keeps its data private and exposes read-only accessors
//  (const-correctness: the renderer can LOOK at Kizikiza but not change it).
// =============================================================================
#pragma once

#include "core/Rect.hpp"
#include "core/Timer.hpp"
#include "core/Vec2.hpp"
#include "game/Events.hpp"
#include "game/Physics.hpp"

#include <optional>
#include <vector>

namespace alba {

/// A painted block. Lives in World::blocks_. `id` is stable, unlike the index,
/// which changes when earlier blocks are erased.
struct PaintBlock {
    int id = 0;
    Rect rect;
    float age = 0.0f;   ///< seconds since painted
    float eaten = 0.0f; ///< 0 = whole, 1 = gone
    bool beingEaten = false;
    int pattern = 0; ///< which kitenge pattern the renderer uses
    int palette = 0; ///< which colour set

    bool eatFromLeft = true; ///< Kizikiza chews from the end nearest to it

    /// The part that is still solid. Kizikiza eats a block from one END, so
    /// a bridge vanishes progressively towards Kato: you can see the danger
    /// coming, and when the bitten edge reaches his feet, he falls.
    [[nodiscard]] Rect solidRect() const {
        const float bitten = rect.w * eaten;
        return eatFromLeft ? Rect{rect.x + bitten, rect.y, rect.w - bitten, rect.h}
                           : Rect{rect.x, rect.y, rect.w - bitten, rect.h};
    }
};

enum class KizState { Follow, Hunt, Eat, Sleep };

const char* stateName(KizState s);

class Kizikiza {
public:
    explicit Kizikiza(Vec2 spawnCenter);

    /// Everything Kizikiza needs to know about the world for one step.
    struct View {
        Vec2 katoCenter;
        int katoFacing = 1; ///< +1 right, -1 left
        std::vector<PaintBlock>* blocks = nullptr;
        const std::vector<Solid>* solids = nullptr; ///< for falling while asleep
        float levelBottom = 0.0f;
        Vec2 groundCarry{}; ///< platform movement under the sleeping body
    };

    void update(float dt, const View& view, std::vector<GameEvent>& events);

    /// Kato offers a ffene. Returns true if Kizikiza fell asleep.
    bool feed();
    void shrink();
    /// Move the sleeping body (used to push it out of walls when it falls asleep).
    void placeBody(Vec2 center);

    // ---- read-only accessors (const member functions) ------------------------
    [[nodiscard]] KizState state() const { return state_; }
    [[nodiscard]] Vec2 center() const { return pos_; }
    [[nodiscard]] Vec2 prevCenter() const { return prevPos_; }
    [[nodiscard]] float stateTime() const { return stateTime_; }
    [[nodiscard]] bool asleep() const { return state_ == KizState::Sleep; }
    [[nodiscard]] bool shrunk() const { return shrink_.running(); }
    [[nodiscard]] float sleepFractionLeft() const { return sleep_.fractionLeft(); }
    [[nodiscard]] float sleepSecondsLeft() const { return sleep_.remaining(); }
    [[nodiscard]] float shrinkSecondsLeft() const { return shrink_.remaining(); }
    [[nodiscard]] float scale() const { return scale_; }
    [[nodiscard]] int targetBlockId() const { return targetId_; }
    [[nodiscard]] Vec2 velocity() const { return vel_; }
    [[nodiscard]] const Body& body() const { return body_; }

    /// The solid rectangle while asleep, std::nullopt otherwise.
    [[nodiscard]] std::optional<Rect> solidBox() const;

private:
    void enter(KizState s);
    void updateFollow(float dt, const View& view);
    void updateHunt(float dt, const View& view);
    void updateEat(float dt, const View& view, std::vector<GameEvent>& events);
    void updateSleep(float dt, const View& view, std::vector<GameEvent>& events);
    PaintBlock* findBlock(std::vector<PaintBlock>& blocks, int id) const;
    PaintBlock* nearestHuntable(std::vector<PaintBlock>& blocks) const;
    void releaseTarget(std::vector<PaintBlock>* blocks);

    KizState state_ = KizState::Follow;
    Vec2 pos_;
    Vec2 prevPos_;
    Vec2 vel_;
    float stateTime_ = 0.0f;
    float bobPhase_ = 0.0f;
    float chompTimer_ = 0.0f;
    float scale_ = 1.0f;
    int targetId_ = -1;
    Countdown sleep_;
    Countdown shrink_;
    Body body_; ///< only used while asleep
    bool releasePending_ = false;
};

} // namespace alba
