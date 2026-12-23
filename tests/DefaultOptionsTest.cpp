#include <doctest/doctest.h>

#include "SharedConstants.h"
#include "TestWorld.h"
#include "client/Options.h"
#include "client/PlayerName.h"
#include "client/Sensitivity.h"
#include "client/multiplayer/MultiPlayerLevel.h"
#include "server/ServerSettings.h"
#include "util/Random.h"
#include "world/Difficulty.h"
#include "world/level/LevelSettings.h"
#include "world/level/storage/MemoryLevelStorage.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <string>

namespace {

bool isWord(std::string_view word) {
    const auto isLower = [](char c) { return c >= 'a' && c <= 'z'; };
    return word.size() >= 3 && word.size() <= 7 && word[0] >= 'A' && word[0] <= 'Z' &&
           std::all_of(word.begin() + 1, word.end(), isLower);
}

} // namespace

TEST_CASE("Words of a random name fit the servers") {
    // With the longest words, 7 + 7 letters, and a number of two digits the name has 16 characters
    for (const auto words : {PlayerName::adjectives(), PlayerName::nouns()}) {
        CHECK(words.size() >= 64);
        CHECK(std::set<std::string_view>(words.begin(), words.end()).size() == words.size());
        for (std::string_view word : words) {
            CAPTURE(word);
            CHECK(isWord(word));
        }
    }
}

TEST_CASE("A random name is two words and two digits") {
    Random random(1);
    std::set<std::string> names;
    for (int i = 0; i < 1000; ++i) {
        const std::string name = PlayerName::random(random);
        CAPTURE(name);
        CHECK(name.size() <= 16);
        CHECK(std::all_of(name.begin(), name.end(), [](unsigned char c) { return std::isalnum(c); }));
        const int number = std::stoi(name.substr(name.size() - 2));
        CHECK(number >= 20);
        CHECK(number <= 59);
        names.insert(name);
    }
    CHECK(names.size() > 990);
}

TEST_CASE("A finger turns the camera equally on screens of any density") {
    const auto speedPerMillimeter = [](float dpi) {
        const float pixelsPerMillimeter = dpi / 25.4f;
        return Sensitivity::toSpeed(Sensitivity::defaultForTouch(pixelsPerMillimeter)) * pixelsPerMillimeter;
    };
    for (const float dpi : {240.f, 320.f, 420.f, 560.f}) {
        CAPTURE(dpi);
        CHECK(speedPerMillimeter(dpi) == doctest::Approx(speedPerMillimeter(160)));
    }
}

TEST_CASE("New games are of normal difficulty") {
    CHECK(Options().difficulty == Difficulty::NORMAL);
    CHECK(ServerSettings().difficulty == Difficulty::NORMAL);
}

TEST_CASE("A guest is on normal difficulty until the host tells its own") {
    initWorldStatics();
    MemoryLevelStorage storage;
    MultiPlayerLevel level(&storage, "guest", LevelSettings(1, GameType::Survival), SharedConstants::StorageVersion);
    CHECK(level.difficulty == Difficulty::NORMAL);
}
