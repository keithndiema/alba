// =============================================================================
//  tests/test_playthrough.cpp — every level is PROVEN solvable.
//
//  For each level listed in assets/levels/levels.txt there must be a scripted
//  "robot player" (src/game/Solutions.cpp) that completes it using only the
//  controls a person has: move, jump, paint, feed. The World runs exactly as
//  in the real game, at 60 steps per second. If you add a level without a
//  solution, this test fails, so no unsolvable level can ever ship.
//
//  Each level also has a NEGATIVE test: the obvious attempt WITHOUT that
//  level's new idea must fail. That shows the level really teaches the idea
//  (for example, level 4 cannot be finished without making Kizikiza sleep).
//
//  Debugging tip:  ALBA_TRACE=1 ./build/alba_tests -tc="*Level 5*"
// =============================================================================
#include "TestUtil.hpp"

#include "game/Solutions.hpp"

#include <cstdlib>
#include <iostream>

using namespace alba;
using namespace alba::script;

namespace {

constexpr float T = tuning::kTile;

std::ostream* traceStream() {
    return std::getenv("ALBA_TRACE") ? &std::cout : nullptr;
}

void requireNoWin(const std::string& file, const Script& s, int maxFrames = 60 * 40) {
    const RunResult r = run(test::levelFile(file), s, maxFrames, traceStream());
    INFO(file << " -> " << r.log);
    CHECK(r.status != WorldStatus::Won);
}

} // namespace

TEST_CASE("Every shipped level is solved by its scripted playthrough") {
    const auto files = parseLevelIndex(test::readFile(std::string(ALBA_LEVEL_DIR) + "/levels.txt"));
    REQUIRE(files.size() >= 8);
    for (const auto& file : files) {
        SUBCASE(file.c_str()) {
            const auto solution = solutionFor(file);
            REQUIRE_MESSAGE(solution.has_value(), "no solution script for " << file);
            const Level lvl = test::levelFile(file);
            const RunResult r = run(lvl, *solution, 60 * 60, traceStream());
            INFO(file << " -> " << r.log);
            CHECK_FALSE(r.scriptTimedOut);
            CHECK(r.status == WorldStatus::Won);
            MESSAGE(file << " solved in " << r.frames / 60.0 << " s (par " << lvl.parSeconds
                         << " s)");
        }
    }
}

// ---- Negative tests: the level's idea is REQUIRED -------------------------------

TEST_CASE("Level 1 negative: walking without jumping falls into the pit") {
    requireNoWin("01_first_light.txt", {Hold{1, false, 60 * 10}});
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

TEST_CASE("Level 3 negative: dawdle and Kizikiza eats the bridge") {
    requireNoWin("03_hungry_shadow.txt", {
                                             WalkTo{tileX(9)},
                                             Paint{{10 * T, 12 * T, 8 * T, 24}},
                                             Wait{60 * 4},
                                             WalkTo{tileX(32)},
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

TEST_CASE("Level 5 negative: the thorn pit is too wide to jump") {
    requireNoWin("05_rolling_ledges.txt", {
                                              RunJump{5 * T - 10, 1, 12, 6},
                                              WalkTo{tileX(7)},
                                              RunJump{10 * T - 16, 1, 30, 60},
                                              WalkTo{tileX(39)},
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
