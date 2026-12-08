#include <doctest/doctest.h>

#include <cstddef>
#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "SharedConstants.h"
#include "TestWorld.h"
#include "server/ServerLevel.h"
#include "world/level/LevelSettings.h"
#include "world/level/storage/MemoryLevelStorage.h"

namespace {

std::string newWorldHashes(long seed) {
    initWorldStatics();
    MemoryLevelStorage storage;
    std::unique_ptr<ServerLevel> level(new ServerLevel(
        &storage, "golden", LevelSettings(seed, GameType::Creative), SharedConstants::GeneratorVersion));
    generateWorld(*level);
    return worldHashes(*level);
}

bool readFile(const std::string& path, std::string& text) {
    std::ifstream file(path, std::ios::binary);
    if (!file)
        return false;
    std::ostringstream content;
    content << file.rdbuf();
    text = content.str();
    return true;
}

void writeFile(const std::string& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary);
    file << text;
}

// Lines without the '\r' that a Windows checkout adds.
std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> result;
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        result.push_back(line);
    }
    return result;
}

std::vector<std::string> words(const std::string& line) {
    std::vector<std::string> result;
    std::istringstream stream(line);
    std::string word;
    while (stream >> word)
        result.push_back(word);
    return result;
}

std::string describeDifferences(const std::vector<std::string>& expected, const std::vector<std::string>& actual) {
    if (expected.size() != actual.size())
        return std::to_string(expected.size()) + " lines expected, " + std::to_string(actual.size()) + " generated";

    const std::size_t shown = 10;
    std::vector<std::string> found;
    for (std::size_t i = 0; i < expected.size(); ++i) {
        if (expected[i] == actual[i])
            continue;
        const std::vector<std::string> e = words(expected[i]);
        const std::vector<std::string> a = words(actual[i]);
        std::string what;
        if (e.size() == 4 && a.size() == 4 && e[0] == a[0] && e[1] == a[1]) {
            what = "chunk " + a[0] + " " + a[1] + ":";
            if (e[2] != a[2])
                what += " blocks";
            if (e[3] != a[3])
                what += " light";
        } else {
            what = "'" + expected[i] + "' -> '" + actual[i] + "'";
        }
        found.push_back(what);
    }

    std::string text = "lines that differ: " + std::to_string(found.size()) + " of " + std::to_string(expected.size());
    for (std::size_t i = 0; i < found.size() && i < shown; ++i)
        text += "\n  " + found[i];
    if (found.size() > shown)
        text += "\n  ...";
    return text;
}

} // namespace

TEST_CASE("A new world matches its golden file") {
    for (long seed : {1L, -987654321L, 2147483647L}) {
        CAPTURE(seed);
        const std::string base = std::string(PEWIKU_TEST_DATA) + "/golden/seed-" + std::to_string(seed);
        const std::string goldenPath = base + ".txt";
        const std::string actualPath = base + ".actual.txt";

        const std::string actual = newWorldHashes(seed);
        std::string golden;
        const bool found = readFile(goldenPath, golden);
        const std::vector<std::string> expectedLines = lines(golden);
        const std::vector<std::string> actualLines = lines(actual);
        const bool same = found && expectedLines == actualLines;
        if (same)
            std::remove(actualPath.c_str());
        else
            writeFile(actualPath, actual);

        if (!found)
            FAIL_CHECK("no " << goldenPath << "; check " << actualPath << " and rename it");
        else
            CHECK_MESSAGE(same, describeDifferences(expectedLines, actualLines) << "\nthe new world is in " << actualPath);
    }
}
