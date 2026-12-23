#include "LevelSettings.h"
#include <cstdio>
#include "../../platform/time.h"
#include "../../util/StringUtils.h"

int LevelSettings::parseSeed(const std::string& text) {
    const std::string seed = Util::stringTrim(text);
    int number;
    if (seed.empty()) return (int)getEpochTimeS();
    if (sscanf(seed.c_str(), "%d", &number) == 1) return number;
    return Util::hashCode(seed);
}
