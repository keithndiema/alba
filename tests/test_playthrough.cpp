// =============================================================================
//  tests/test_playthrough.cpp — every level is PROVEN solvable.
//
//  For each level in assets/levels/ there is a scripted "robot player" that
//  completes it using only the controls a person has (move, jump, paint,
//  feed). The World runs exactly as in the real game, at 60 steps per second.
//
//  Each level also has a NEGATIVE test: the obvious attempt WITHOUT the
//  level's new idea must fail. That shows the level really teaches that idea
//  (for example, level 4 cannot be finished without making Kizikiza sleep).
// =============================================================================
#include "TestUtil.hpp"

#include "game/Autopilot.hpp"

#include <cstdlib>
#include <iostream>

using namespace alba;
using namespace alba::script;

namespace {

constexpr float T = tuning::kTile;

/// Kizikiza has caught up and floats in its usual spot behind Kato.
bool kizSettled(const World& w) {
    const auto& k = w.kizikiza();
    if (!k || k->state() != KizState::Follow) return false;
    const Vec2 kato = w.player().body.box.center();
    const float wantX = kato.x - static_cast<float>(w.player().facing) * tuning::kKizFollowDX;
    return std::fabs(k->center().x - wantX) < 6.0f && w.canFeed();
}
bool kizLanded(const World& w) {
    return w.kizikiza() && w.kizikiza()->asleep() && w.kizikiza()->body().onGround;
}
float kizX(const World& w) {
    return w.kizikiza()->center().x;
}

void requireWin(const std::string& file, const Script& s, int maxFrames = 60 * 60) {
    const Level lvl = test::levelFile(file);
    const RunResult r = run(lvl, s, maxFrames, std::getenv("ALBA_TRACE") ? &std::cout : nullptr);
    INFO(file << " -> " << r.log);
    CHECK_FALSE(r.scriptTimedOut);
    CHECK(r.status == WorldStatus::Won);
    MESSAGE(file << " solved in " << r.frames / 60.0 << " s (par " << lvl.parSeconds << " s)");
}

void requireNoWin(const std::string& file, const Script& s, int maxFrames = 60 * 40) {
    const RunResult r =
        run(test::levelFile(file), s, maxFrames, std::getenv("ALBA_TRACE") ? &std::cout : nullptr);
    INFO(file << " -> " << r.log);
    CHECK(r.status != WorldStatus::Won);
}

} // namespace

// -----------------------------------------------------------------------------
TEST_CASE("Level 1 'First Light' is solvable by walking and jumping") {
    requireWin("01_first_light.txt", {
                                         RunJump{9 * T - 40, 1, 14, 6},  // hop the bump
                                         RunJump{14 * T - 14, 1, 20, 8}, // leap the pit
                                         RunJump{21 * T - 50, 1, 20, 8}, // up the step
                                         WalkTo{tileX(30)},
                                     });
}
TEST_CASE("Level 1 negative: walking without jumping falls into the pit") {
    requireNoWin("01_first_light.txt", {Hold{1, false, 60 * 10}});
}

// -----------------------------------------------------------------------------
TEST_CASE("Level 2 'First Stroke' is solvable by painting a step") {
    requireWin("02_first_stroke.txt", {
                                          WalkTo{tileX(9)},
                                          Paint{tiles(11, 11, 2, 1)},
                                          RunJump{10 * T + 10, 1, 20, 4},
                                          JumpTo{tileX(13.5f), 20, {}},
                                          WalkTo{tileX(26)},
                                      });
}
TEST_CASE("Level 2 negative: the wall is too high to jump without paint") {
    requireNoWin("02_first_stroke.txt", {
                                            WalkTo{tileX(9)},
                                            RunJump{10 * T + 10, 1, 30, 30},
                                            JumpTo{tileX(16), 30, {}},
                                            JumpTo{tileX(16), 30, {}},
                                            WalkTo{tileX(26)},
                                        });
}

// -----------------------------------------------------------------------------
TEST_CASE("Level 3 'Hungry Shadow' is solvable by painting a bridge and hurrying") {
    requireWin("03_hungry_shadow.txt", {
                                           WalkTo{tileX(9)},
                                           Paint{{10 * T, 12 * T, 8 * T, 24}},
                                           WalkTo{tileX(32)},
                                       });
}
TEST_CASE("Level 3 negative: dawdle and Kizikiza eats the bridge") {
    requireNoWin("03_hungry_shadow.txt", {
                                             WalkTo{tileX(9)},
                                             Paint{{10 * T, 12 * T, 8 * T, 24}},
                                             Wait{60 * 4},
                                             WalkTo{tileX(32)},
                                         });
}

// -----------------------------------------------------------------------------
TEST_CASE("Level 4 'Sweet Ffene' is solvable by feeding Kizikiza and climbing it") {
    requireWin("04_sweet_ffene.txt", {
                                         WalkTo{tileX(13)},
                                         WaitUntil{kizSettled},
                                         Feed{},
                                         WaitUntil{kizLanded},
                                         JumpTo{0, 20, kizX},
                                         JumpTo{tileX(14.5f), 20, {}},
                                         WalkTo{tileX(26)},
                                     });
}
TEST_CASE("Level 4 negative: without a sleeping Kizikiza the wall cannot be climbed") {
    requireNoWin("04_sweet_ffene.txt", {
                                           WalkTo{tileX(13)},
                                           JumpTo{tileX(14.5f), 30, {}},
                                           JumpTo{tileX(14.5f), 30, {}},
                                           WalkTo{tileX(26)},
                                       });
}

// -----------------------------------------------------------------------------
TEST_CASE("Level 5 'Rolling Ledges' is solvable by riding both platforms") {
    const auto atLeft = [](int i) {
        return [i](const World& w) {
            const auto& p = w.platforms()[static_cast<std::size_t>(i)];
            return p.rect.x <= p.minX + 2.0f;
        };
    };
    const auto atRight = [](int i) {
        return [i](const World& w) {
            const auto& p = w.platforms()[static_cast<std::size_t>(i)];
            return p.rect.x >= p.maxX - 2.0f;
        };
    };
    requireWin("05_rolling_ledges.txt", {
                                            RunJump{5 * T - 10, 1, 12, 6}, // onto the ledge
                                            WalkTo{tileX(9)},
                                            WaitUntil{atLeft(0)},
                                            Hold{1, false, 20},
                                            WaitUntil{atRight(0)},
                                            Hold{1, false, 16},
                                            WalkTo{tileX(22)},
                                            WaitUntil{atLeft(1)},
                                            Hold{1, false, 10},
                                            WaitUntil{atRight(1)},
                                            WalkTo{tileX(39)},
                                        });
}
TEST_CASE("Level 5 negative: the thorn pit is too wide to jump") {
    requireNoWin("05_rolling_ledges.txt", {
                                              RunJump{5 * T - 10, 1, 12, 6},
                                              WalkTo{tileX(7)},
                                              RunJump{10 * T - 16, 1, 30, 60},
                                              WalkTo{tileX(39)},
                                          });
}

// -----------------------------------------------------------------------------
TEST_CASE("Level 6 'Heavy Heart' is solvable: sleeping Kizikiza holds the plate") {
    requireWin("06_heavy_heart.txt",
               {
                   WalkTo{tileX(9.6f), 3.0f},
                   Hold{0.1f, false, 1}, // face right, so Kizikiza floats over the plate
                   WaitUntil{kizSettled},
                   Feed{},
                   WaitUntil{kizLanded},
                   WaitUntil{[](const World& w) { return w.gateOpen() >= 1.0f; }},
                   WalkTo{tileX(32)},
               });
}
TEST_CASE("Level 6 negative: Kato alone cannot hold the plate and reach the gate") {
    requireNoWin("06_heavy_heart.txt",
                 {
                     WalkTo{tileX(9)},
                     WaitUntil{[](const World& w) { return w.gateOpen() >= 1.0f; }},
                     WalkTo{tileX(32)},
                 });
}

// -----------------------------------------------------------------------------
TEST_CASE("Level 7 'Friends Nearby' is solvable: Mukisa's hug keeps the paint safe") {
    requireWin("07_friends_nearby.txt", {
                                            WalkTo{tileX(8.6f)}, // passes Mukisa on the way
                                            Paint{{10 * T, 12 * T - 24, T, 24}},
                                            Jump{1, 14, 10}, // hop over our own block
                                            RunJump{16 * T - 30, 1, 14, 4},
                                            RunJump{24 * T - 30, 1, 14, 4},
                                            RunJump{30 * T - 40, 1, 20, 6},
                                            WalkTo{tileX(42)},
                                        });
}
TEST_CASE("Level 7 negative: skip Mukisa and the block is eaten before the gate") {
    requireNoWin("07_friends_nearby.txt", {
                                              RunJump{4 * T - 10, 1, 20, 4}, // leap over Mukisa
                                              WalkTo{tileX(8.6f)},
                                              Paint{{10 * T, 12 * T - 24, T, 24}},
                                              Jump{1, 14, 10},
                                              RunJump{16 * T - 30, 1, 14, 4},
                                              RunJump{24 * T - 30, 1, 14, 4},
                                              RunJump{30 * T - 40, 1, 20, 6},
                                              WalkTo{tileX(42)},
                                          });
}

// -----------------------------------------------------------------------------
TEST_CASE("Level 8 'Night Burrow' is solvable: glowing bridge, then a sleeping step") {
    requireWin("08_night_burrow.txt", {
                                          WalkTo{tileX(15)},
                                          Paint{{16 * T, 12 * T, 8 * T, 24}},
                                          WalkTo{tileX(32)},
                                          WaitUntil{kizSettled},
                                          Feed{},
                                          WaitUntil{kizLanded},
                                          JumpTo{0, 20, kizX},
                                          JumpTo{tileX(33.5f), 20, {}},
                                          WalkTo{tileX(44)},
                                      });
}
TEST_CASE("Level 8 negative: without feeding, the last wall stops Kato") {
    requireNoWin("08_night_burrow.txt", {
                                            WalkTo{tileX(15)},
                                            Paint{{16 * T, 12 * T, 8 * T, 24}},
                                            WalkTo{tileX(32)},
                                            JumpTo{tileX(33.5f), 30, {}},
                                            JumpTo{tileX(33.5f), 30, {}},
                                            WalkTo{tileX(44)},
                                        });
}
