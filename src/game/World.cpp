#include "game/World.hpp"

#include "core/MathUtil.hpp"
#include "game/Tuning.hpp"

#include <algorithm>
#include <cmath>

namespace alba {

using namespace tuning;

const char* describe(PaintRejection r) {
    switch (r) {
    case PaintRejection::None:
        return "";
    case PaintRejection::NoInkInLevel:
        return "No paint in this burrow";
    case PaintRejection::TooSmall:
        return "Too small - drag a bigger shape";
    case PaintRejection::NotEnoughInk:
        return "Not enough ink";
    case PaintRejection::OverlapsKato:
        return "Can't paint on top of Kato";
    case PaintRejection::Blocked:
        return "Something is in the way";
    case PaintRejection::TooMany:
        return "Too many blocks at once";
    case PaintRejection::OutOfBounds:
        return "Paint inside the burrow";
    case PaintRejection::OutOfReach:
        return "Too far for your brush";
    }
    return "";
}

World::World(Level level) : level_(std::move(level)) {
    player_.body.box = Rect::fromBottomCenter(level_.playerFoot, kPlayerW, kPlayerH);
    player_.prevBox = player_.body.box;
    ink_ = level_.ink;
    if (level_.kizSpawn) kiz_.emplace(*level_.kizSpawn);

    for (const auto& spec : level_.platforms) {
        MovingPlatform p;
        p.rect = spec.rect;
        p.prevRect = spec.rect;
        p.minX = spec.minX;
        p.maxX = spec.maxX;
        platforms_.push_back(p);
    }
    for (const auto& f : level_.fruits)
        fruits_.push_back({f, false});
    for (const auto& h : level_.helpers)
        helpers_.push_back({h.foot, h.name, 0.0f, 0.0f});

    // Reserve once so step() never allocates (good for a smooth 60 FPS).
    events_.reserve(64);
    scratchSolids_.reserve(128);
    blocks_.reserve(static_cast<std::size_t>(kMaxBlocks));
}

Rect World::friendRect() const {
    return Rect::fromBottomCenter(level_.friendFoot, 34.0f, 44.0f);
}

bool World::tileSolid(int col, int row) const {
    // The left and right edges of the map are walls; the bottom is a pit.
    if (col < 0 || col >= level_.cols) return true;
    const TileType t = level_.at(col, row);
    if (t == TileType::Soil) return true;
    if (t == TileType::Gate) return gateOpen_ < 0.95f;
    return false;
}

void World::gatherSolids(const Rect& area, std::vector<Solid>& out, bool includeKizikiza) const {
    out.clear();
    const int c0 = static_cast<int>(std::floor(area.left() / kTile)) - 1;
    const int c1 = static_cast<int>(std::floor(area.right() / kTile)) + 1;
    const int r0 = std::max(0, static_cast<int>(std::floor(area.top() / kTile)) - 1);
    const int r1 =
        std::min(level_.rows - 1, static_cast<int>(std::floor(area.bottom() / kTile)) + 1);
    for (int r = r0; r <= r1; ++r)
        for (int c = c0; c <= c1; ++c)
            if (tileSolid(c, r)) {
                const bool gate = level_.at(c, r) == TileType::Gate;
                out.push_back(
                    {Level::tileRect(c, r), gate ? SolidKind::Gate : SolidKind::Tile, -1});
            }
    for (const auto& b : blocks_)
        if (b.eaten < 1.0f && b.rect.overlaps(area))
            out.push_back({b.solidRect(), SolidKind::Block, b.id});
    for (std::size_t i = 0; i < platforms_.size(); ++i)
        if (platforms_[i].rect.overlaps(area))
            out.push_back({platforms_[i].rect, SolidKind::Platform, static_cast<int>(i)});
    if (includeKizikiza && kiz_)
        if (auto box = kiz_->solidBox()) out.push_back({*box, SolidKind::Kizikiza, 0});
}

Rect World::snapPaintRect(const Rect& raw) {
    // Snap both corners to the 12 px grid so blocks line up neatly with tiles.
    const auto snap = [](float v) { return std::round(v / kPaintGrid) * kPaintGrid; };
    const float l = snap(raw.left());
    const float t = snap(raw.top());
    const float r = snap(raw.right());
    const float b = snap(raw.bottom());
    return {l, t, r - l, b - t};
}

float World::paintCost(const Rect& r) {
    return r.area() * kInkPerPixelArea;
}

PaintOutcome World::tryPaint(const Rect& raw, bool commit) {
    PaintOutcome out;
    out.rect = snapPaintRect(raw);
    out.cost = paintCost(out.rect);
    const Rect& r = out.rect;

    const auto reject = [&](PaintRejection why) {
        out.reason = why;
        if (commit) events_.push_back({EventType::PaintRejected, r.center(), 0.0f});
        return out;
    };

    if (level_.ink <= 0.0f) return reject(PaintRejection::NoInkInLevel);
    if (r.w < kPaintMinSide || r.h < kPaintMinSide || r.area() < kPaintMinArea)
        return reject(PaintRejection::TooSmall);
    if (r.left() < 0 || r.right() > level_.widthPx() || r.top() < 0 ||
        r.bottom() > level_.heightPx())
        return reject(PaintRejection::OutOfBounds);
    if (r.overlaps(player_.body.box.expanded(2.0f))) return reject(PaintRejection::OverlapsKato);
    {
        // Brush reach: distance from Kato's centre to the nearest point of the block.
        const Vec2 c = player_.body.box.center();
        const float nx = clampv(c.x, r.left(), r.right());
        const float ny = clampv(c.y, r.top(), r.bottom());
        if ((Vec2{nx, ny} - c).length() > kPaintReach) return reject(PaintRejection::OutOfReach);
    }
    if (static_cast<int>(blocks_.size()) >= kMaxBlocks) return reject(PaintRejection::TooMany);
    for (const auto& b : blocks_)
        if (r.overlaps(b.rect)) return reject(PaintRejection::Blocked);
    for (const auto& p : platforms_)
        if (r.overlaps(p.rect)) return reject(PaintRejection::Blocked);
    if (kiz_)
        if (auto box = kiz_->solidBox(); box && r.overlaps(*box))
            return reject(PaintRejection::Blocked);
    if (r.overlaps(friendRect())) return reject(PaintRejection::Blocked);
    if (out.cost > ink_ + 1e-4f) return reject(PaintRejection::NotEnoughInk);

    out.accepted = true;
    if (commit) {
        ink_ = std::max(0.0f, ink_ - out.cost);
        PaintBlock b;
        b.id = nextBlockId_++;
        b.rect = r;
        b.pattern = b.id % 3;
        b.palette = (b.id * 7) % 5;
        blocks_.push_back(b);
        events_.push_back({EventType::Paint, r.center(), out.cost});
    }
    return out;
}

bool World::canFeed() const {
    if (!kiz_ || kiz_->asleep() || player_.fruit <= 0) return false;
    return distance(player_.body.box.center(), kiz_->center()) <= kKizFeedRange;
}

void World::tryFeed() {
    if (!canFeed()) {
        events_.push_back({EventType::FeedFailed, player_.body.box.center(), 0.0f});
        return;
    }
    if (kiz_->feed()) {
        --player_.fruit;
        // Awake, Kizikiza is a shadow and may drift through walls. Asleep it is
        // solid, so if it fell asleep inside the ground, slide it towards Kato
        // (who is always standing in open space) until it fits.
        Rect box = *kiz_->solidBox();
        const float dir = player_.body.box.center().x < box.center().x ? -1.0f : 1.0f;
        const auto blocked = [this](const Rect& r) {
            gatherSolids(r, scratchSolids_, false);
            for (const Solid& s : scratchSolids_)
                if (s.kind == SolidKind::Tile || s.kind == SolidKind::Gate)
                    if (s.rect.overlaps(r)) return true;
            return false;
        };
        for (int i = 0; i < 64 && blocked(box); ++i)
            box.x += dir * 4.0f;
        kiz_->placeBody(box.center());
        events_.push_back({EventType::Fed, kiz_->center(), 0.0f});
    }
}

Vec2 World::carryFor(const Body& body) const {
    if (!body.onGround) return {};
    if (body.groundKind == SolidKind::Platform && body.groundIndex >= 0 &&
        body.groundIndex < static_cast<int>(platforms_.size()))
        return platforms_[static_cast<std::size_t>(body.groundIndex)].delta;
    if (body.groundKind == SolidKind::Kizikiza) return kizCarry_;
    return {};
}

void World::die() {
    if (status_ != WorldStatus::Playing) return;
    status_ = WorldStatus::Dead;
    statusTime_ = 0.0f;
    events_.push_back({EventType::Death, player_.body.box.center(), 0.0f});
}

// -----------------------------------------------------------------------------
//  One fixed step
// -----------------------------------------------------------------------------
void World::step(const InputFrame& input) {
    const float dt = kStep;
    events_.clear();
    statusTime_ += dt;
    player_.prevBox = player_.body.box;

    updatePlatforms(dt);

    if (status_ == WorldStatus::Playing) {
        time_ += dt;
        if (input.paint) tryPaint(*input.paint, true);
        if (input.feedPressed) tryFeed();
        updatePlayer(input, dt);
    } else if (status_ == WorldStatus::Won) {
        // Let Kato settle into the hug: no input, just gravity.
        updatePlayer(InputFrame{}, dt);
    }

    for (auto& b : blocks_)
        b.age += dt;
    updateKizikiza(dt);

    // Remove fully eaten blocks: the classic erase-remove idiom.
    const auto firstGone =
        std::remove_if(blocks_.begin(), blocks_.end(), [this](const PaintBlock& b) {
            if (b.eaten >= 1.0f) {
                events_.push_back({EventType::BlockEaten, b.rect.center(), 0.0f});
                return true;
            }
            return false;
        });
    blocks_.erase(firstGone, blocks_.end());

    updateGates(dt);
    if (status_ == WorldStatus::Playing) updateInteractions(dt);
}

void World::updatePlatforms(float dt) {
    for (auto& p : platforms_) {
        p.prevRect = p.rect;
        if (p.dwell > 0.0f) {
            p.dwell -= dt;
            p.delta = {};
            continue;
        }
        float nx = p.rect.x + p.dir * kPlatformSpeed * dt;
        if (nx <= p.minX) {
            nx = p.minX;
            p.dir = 1.0f;
            p.dwell = kPlatformDwell;
        } else if (nx >= p.maxX) {
            nx = p.maxX;
            p.dir = -1.0f;
            p.dwell = kPlatformDwell;
        }
        p.delta = {nx - p.rect.x, 0.0f};
        p.rect.x = nx;
    }
}

void World::updatePlayer(const InputFrame& in, float dt) {
    Body& body = player_.body;
    const bool wasGrounded = body.onGround;

    // ---- Timers: coyote time and jump buffer --------------------------------
    // Coyote time: for 0.1 s after walking off a ledge you can still jump,
    // like the cartoon coyote who hangs in the air before falling.
    if (body.onGround)
        player_.coyote.start(kCoyoteTime);
    else
        player_.coyote.tick(dt);
    // Jump buffer: a press up to 0.12 s BEFORE landing is remembered and
    // fires on touchdown, so the game never "eats" an early tap.
    if (in.jumpPressed)
        player_.jumpBuffer.start(kJumpBufferTime);
    else
        player_.jumpBuffer.tick(dt);

    // ---- Horizontal: accelerate towards the target speed ------------------------
    const float move = clampv(in.moveX, -1.0f, 1.0f);
    const float target = move * kRunSpeed;
    const bool accelerating = std::fabs(move) > 0.01f;
    const float rate = body.onGround ? (accelerating ? kGroundAccel : kGroundDecel)
                                     : (accelerating ? kAirAccel : kAirDecel);
    body.vel.x = approach(body.vel.x, target, rate * dt);
    if (move > 0.01f) player_.facing = 1;
    if (move < -0.01f) player_.facing = -1;

    // ---- Jump ----------------------------------------------------------------------
    if (player_.jumpBuffer.running() && (body.onGround || player_.coyote.running())) {
        body.vel.y = -kJumpVelocity;
        body.onGround = false;
        player_.jumpBuffer.stop();
        player_.coyote.stop();
        player_.jumpCutAvailable = true;
        events_.push_back({EventType::Jump, body.box.bottomCenter(), 0.0f});
    }
    // Variable jump height: let go early and you keep only 45% of the
    // upward speed, so a tap is a hop and a hold is a full jump.
    if (player_.jumpCutAvailable && !in.jumpHeld && body.vel.y < 0.0f) {
        body.vel.y *= kJumpCutMul;
        player_.jumpCutAvailable = false;
    }
    if (body.vel.y >= 0.0f) player_.jumpCutAvailable = false;

    // ---- Gravity (heavier when falling: snappier, less floaty) -----------------
    const float g = body.vel.y < 0.0f ? kGravity : kGravity * kFallGravityMul;
    body.vel.y = std::min(body.vel.y + g * dt, kMaxFallSpeed);

    // ---- Move and collide -------------------------------------------------------------
    const Vec2 carry = carryFor(body);
    const Vec2 delta = body.vel * dt + carry;
    gatherSolids(body.box.translated(delta).expanded(kTile), scratchSolids_, true);
    const MoveResult res = moveAndCollide(body, delta, scratchSolids_);

    if (res.landed) {
        events_.push_back({EventType::Land, body.box.bottomCenter(), res.impactSpeed});
        player_.airTime = 0.0f;
    }
    if (!body.onGround) player_.airTime += dt;

    // Footsteps (dust puffs and soft sounds) while running on the ground.
    if (body.onGround && wasGrounded && std::fabs(body.vel.x) > 60.0f) {
        player_.stepTimer -= dt;
        if (player_.stepTimer <= 0.0f) {
            player_.stepTimer = 0.24f;
            events_.push_back(
                {EventType::Footstep, body.box.bottomCenter(), std::fabs(body.vel.x)});
        }
    }
}

void World::updateKizikiza(float dt) {
    if (!kiz_) return;
    Kizikiza::View view;
    view.katoCenter = player_.body.box.center();
    view.katoFacing = player_.facing;
    view.blocks = &blocks_;
    view.levelBottom = level_.heightPx() + kFallDeathMargin;

    const Vec2 before = kiz_->center();
    if (kiz_->asleep()) {
        const Body& kb = kiz_->body();
        view.groundCarry = carryFor(kb);
        gatherSolids(kb.box.expanded(kTile), scratchSolids_, false);
        view.solids = &scratchSolids_;
    }
    kiz_->update(dt, view, events_);
    kizCarry_ = kiz_->asleep() ? kiz_->center() - before : Vec2{};
}

void World::updateGates(float dt) {
    // A plate is pressed while Kato, the (heavy, sleeping) Kizikiza or a painted
    // block rests on it.
    bool pressed = false;
    const Rect katoBox = player_.body.box;
    const std::optional<Rect> kizBox = kiz_ ? kiz_->solidBox() : std::nullopt;
    for (int r = 0; r < level_.rows && !pressed; ++r)
        for (int c = 0; c < level_.cols && !pressed; ++c) {
            if (level_.at(c, r) != TileType::Plate) continue;
            const Rect cell = Level::tileRect(c, r);
            const Rect sensor{cell.x + 4.0f, cell.y + kTile * 0.6f, kTile - 8.0f,
                              kTile * 0.4f + 1.0f};
            if (katoBox.overlaps(sensor) || (kizBox && kizBox->overlaps(sensor))) pressed = true;
            // Painted blocks are solid paint: they can hold a plate down too.
            for (const auto& b : blocks_)
                if (b.eaten < 1.0f && b.solidRect().overlaps(sensor)) pressed = true;
        }
    if (pressed != platePressed_)
        events_.push_back(
            {pressed ? EventType::PlatePressed : EventType::PlateReleased, katoBox.center(), 0.0f});
    platePressed_ = pressed;

    float target = pressed ? 1.0f : 0.0f;
    // Never close a gate on top of Kato.
    if (!pressed) {
        const int c0 = static_cast<int>(katoBox.left() / kTile);
        const int c1 = static_cast<int>(katoBox.right() / kTile);
        const int r0 = static_cast<int>(katoBox.top() / kTile);
        const int r1 = static_cast<int>(katoBox.bottom() / kTile);
        for (int r = r0; r <= r1; ++r)
            for (int c = c0; c <= c1; ++c)
                if (level_.at(c, r) == TileType::Gate && Level::tileRect(c, r).overlaps(katoBox))
                    target = gateOpen_;
    }
    gateOpen_ = approach(gateOpen_, target, kGateSpeed * dt);
}

void World::updateInteractions(float dt) {
    const Rect box = player_.body.box;

    // Fruit
    for (auto& f : fruits_) {
        if (f.collected) continue;
        const float dx = std::max({box.left() - f.pos.x, 0.0f, f.pos.x - box.right()});
        const float dy = std::max({box.top() - f.pos.y, 0.0f, f.pos.y - box.bottom()});
        if (dx * dx + dy * dy <= kFruitRadius * kFruitRadius) {
            f.collected = true;
            ++player_.fruit;
            events_.push_back(
                {EventType::FruitCollected, f.pos, static_cast<float>(player_.fruit)});
        }
    }

    // Helper friends: a visit (a hug) shrinks Kizikiza for a while.
    for (auto& h : helpers_) {
        h.cooldown = std::max(0.0f, h.cooldown - dt);
        h.hugTime = std::max(0.0f, h.hugTime - dt);
        const Rect hr = Rect::fromBottomCenter(h.foot, 40.0f, 44.0f);
        if (h.cooldown <= 0.0f && hr.overlaps(box)) {
            h.cooldown = kHelperCooldown;
            h.hugTime = 1.2f;
            if (kiz_) kiz_->shrink();
            events_.push_back({EventType::Shrunk, h.foot, 0.0f});
        }
    }

    // Thorns (amaggwa): the hurt zone is the lower part of the tile.
    const Rect hurt = box.expanded(-3.0f);
    const int c0 = static_cast<int>(std::floor(hurt.left() / kTile));
    const int c1 = static_cast<int>(std::floor(hurt.right() / kTile));
    const int r0 = static_cast<int>(std::floor(hurt.top() / kTile));
    const int r1 = static_cast<int>(std::floor(hurt.bottom() / kTile));
    for (int r = r0; r <= r1; ++r)
        for (int c = c0; c <= c1; ++c)
            if (level_.at(c, r) == TileType::Thorns) {
                const Rect t = Level::tileRect(c, r);
                const Rect spikes{t.x + 6.0f, t.y + kTile * 0.45f, kTile - 12.0f, kTile * 0.55f};
                if (hurt.overlaps(spikes)) {
                    die();
                    return;
                }
            }

    // Falling out of the burrow.
    if (box.top() > level_.heightPx() + kFallDeathMargin * 0.25f) {
        die();
        return;
    }

    // The goal: a hug from a friend.
    if (box.overlaps(friendRect())) {
        status_ = WorldStatus::Won;
        statusTime_ = 0.0f;
        events_.push_back({EventType::Hug, level_.friendFoot, 0.0f});
    }
}

} // namespace alba
