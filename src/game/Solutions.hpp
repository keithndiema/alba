// =============================================================================
//  game/Solutions.hpp — one known solution script per shipped level.
//
//  Used by:
//    * tests/test_playthrough.cpp — proves every level can be finished;
//    * the game's --autoplay flag  — demo mode and action screenshots.
//
//  Keeping the scripts in ONE place means the demo can never drift away
//  from what the tests verified.
// =============================================================================
#pragma once

#include "game/Autopilot.hpp"

#include <optional>
#include <string>

namespace alba::script {

/// The solution for a level file name such as "03_hungry_shadow.txt",
/// or std::nullopt if there is none.
std::optional<Script> solutionFor(const std::string& levelFile);

// Small predicates that solution scripts (and tests) share.
bool kizSettled(const World& w); ///< Kizikiza floats in its usual spot and can be fed
bool kizLanded(const World& w);  ///< Kizikiza is asleep and resting on something
float kizX(const World& w);      ///< Kizikiza's centre x

} // namespace alba::script
