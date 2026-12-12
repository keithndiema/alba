// tests/test_story.cpp — the shape of the story arc.
#include "doctest.h"

#include "game/SaveData.hpp"
#include "game/Story.hpp"

using namespace alba;

TEST_CASE("Chapters cover levels 1-8 in order, without gaps or overlaps") {
    const auto& ch = story::chapters();
    CHECK(ch.front().firstLevel == 0);
    CHECK(ch.back().lastLevel == 7);
    for (std::size_t i = 1; i < ch.size(); ++i)
        CHECK(ch[i].firstLevel == ch[i - 1].lastLevel + 1);
    for (int level = 0; level < 8; ++level) {
        const int c = story::chapterForLevel(level);
        CHECK(level >= ch[static_cast<std::size_t>(c)].firstLevel);
        CHECK(level <= ch[static_cast<std::size_t>(c)].lastLevel);
    }
    CHECK(story::chapterForLevel(42) == story::kChapterCount - 1);
}

TEST_CASE("Every interlude has panels with captions") {
    for (int i = 0; i <= story::kEpilogue; ++i) {
        CAPTURE(i);
        REQUIRE(story::panelCount(i) >= 2);
        for (int p = 0; p < story::panelCount(i); ++p) {
            const char* caption = story::panel(i, p).caption;
            REQUIRE(caption != nullptr);
            CHECK(caption[0] != '\0');
        }
    }
    CHECK(story::panelCount(-1) == 0);
}

TEST_CASE("Kato's mood lifts across the arc: the shadow shrinks, the burrow warms") {
    const auto& ch = story::chapters();
    for (std::size_t i = 1; i < ch.size(); ++i) {
        CHECK(ch[i].mood.shadowScale < ch[i - 1].mood.shadowScale);
        CHECK(ch[i].mood.warmth > ch[i - 1].mood.warmth);
    }
    CHECK(story::startsChapter(0));
    CHECK(story::startsChapter(4));
    CHECK_FALSE(story::startsChapter(5));
}

TEST_CASE("Which stories were seen is saved and loaded") {
    SaveData d;
    d.storySeen = 0b10101;
    CHECK(SaveData::parse(d.serialize()).storySeen == 0b10101);
    CHECK(SaveData::parse("story_seen=-3").storySeen == 0);
}
