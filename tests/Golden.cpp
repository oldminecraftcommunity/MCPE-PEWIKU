#include "Golden.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <vector>

namespace {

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
        if (!line.empty() && line.back() == '\r') line.pop_back();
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
    if (expected.size() != actual.size()) {
        std::size_t first = 0;
        while (first < expected.size() && first < actual.size() && expected[first] == actual[first])
            ++first;
        const auto show = [first](const std::vector<std::string>& text) {
            return first < text.size() ? "'" + text[first] + "'" : std::string("nothing");
        };
        return std::to_string(expected.size()) + " lines expected, " + std::to_string(actual.size()) +
               " found, the first difference is in line " + std::to_string(first + 1) + ":\n  " + show(expected) +
               " -> " + show(actual);
    }

    const std::size_t shown = 10;
    std::vector<std::string> found;
    for (std::size_t i = 0; i < expected.size(); ++i) {
        if (expected[i] == actual[i]) continue;
        const std::vector<std::string> e = words(expected[i]);
        const std::vector<std::string> a = words(actual[i]);
        std::string what;
        if (e.size() == 4 && a.size() == 4 && e[0] == a[0] && e[1] == a[1]) {
            what = "chunk " + a[0] + " " + a[1] + ":";
            if (e[2] != a[2]) what += " blocks";
            if (e[3] != a[3]) what += " light";
        } else {
            what = "'" + expected[i] + "' -> '" + actual[i] + "'";
        }
        found.push_back(what);
    }

    std::string text = "lines that differ: " + std::to_string(found.size()) + " of " + std::to_string(expected.size());
    for (std::size_t i = 0; i < found.size() && i < shown; ++i)
        text += "\n  " + found[i];
    if (found.size() > shown) text += "\n  ...";
    return text;
}

} // namespace

bool readFile(const std::string& path, std::string& bytes) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    std::ostringstream content;
    content << file.rdbuf();
    bytes = content.str();
    return true;
}

bool checkGolden(const std::string& name, const std::string& actual) {
    const std::string base = std::string(PEWIKU_TEST_DATA) + "/golden/" + name;
    const std::string goldenPath = base + ".txt";
    const std::string actualPath = base + ".actual.txt";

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
        CHECK_MESSAGE(
            same, describeDifferences(expectedLines, actualLines) << "\nthe actual text is in " << actualPath
        );
    return same;
}
