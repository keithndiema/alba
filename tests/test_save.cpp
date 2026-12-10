// tests/test_save.cpp — save file round trip and robustness.
#include "doctest.h"

#include "game/SaveData.hpp"

using namespace alba;

TEST_CASE("Save data survives a serialize/parse round trip") {
    SaveData d;
    d.unlocked = 5;
    d.stars[0] = 3;
    d.stars[3] = 2;
    d.bestTime[1] = 12.5f;
    d.music = false;
    d.sfxVolume = 0.25f;
    d.haptics = false;
    const SaveData back = SaveData::parse(d.serialize());
    CHECK(back.unlocked == 5);
    CHECK(back.stars[0] == 3);
    CHECK(back.stars[3] == 2);
    CHECK(back.bestTime[1] == doctest::Approx(12.5f));
    CHECK_FALSE(back.music);
    CHECK_FALSE(back.haptics);
    CHECK(back.sfxVolume == doctest::Approx(0.25f));
}

TEST_CASE("A damaged save file falls back to safe defaults") {
    const SaveData d = SaveData::parse("unlocked=banana\nstars=9,-4\nsfx_volume=7\nnonsense\n");
    CHECK(d.unlocked == 1);
    CHECK(d.stars[0] == 3); // clamped to 0..3
    CHECK(d.stars[1] == 0);
    CHECK(d.sfxVolume == doctest::Approx(1.0f));
    CHECK(SaveData::parse("").unlocked == 1);
}

TEST_CASE("Finishing a level unlocks the next and keeps the best result") {
    SaveData d;
    CHECK(d.recordResult(0, 2, 20.0f, 8));
    CHECK(d.unlocked == 2);
    CHECK_FALSE(d.recordResult(0, 1, 25.0f, 8)); // worse: nothing changes
    CHECK(d.stars[0] == 2);
    CHECK(d.recordResult(7, 3, 10.0f, 8));
    CHECK(d.unlocked == 8); // never beyond the level count
}

TEST_CASE("Stars: finish, no restarts, beat par") {
    CHECK(computeStars(0, 10.0f, 20.0f) == 3);
    CHECK(computeStars(2, 10.0f, 20.0f) == 2);
    CHECK(computeStars(2, 30.0f, 20.0f) == 1);
}

TEST_CASE("save parsing rejects huge and non-finite numbers") {
    const SaveData d = SaveData::parse(
        "unlocked=99999999999\nstars=1e30,nan,-inf,2\nbest=inf,1e40\nsfx_volume=nan\n");
    CHECK(d.unlocked == 1);
    CHECK(d.stars[0] == 3);
    CHECK(d.stars[1] == 0);
    CHECK(d.stars[2] == 0);
    CHECK(d.stars[3] == 2);
    CHECK(d.bestTime[0] == 0.0f);
    CHECK(d.bestTime[1] == 0.0f);
    CHECK(d.sfxVolume == SaveData{}.sfxVolume);
}
