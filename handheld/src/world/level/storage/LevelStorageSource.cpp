#include "LevelStorageSource.h"
#include "../../../util/StringUtils.h"

// The ids of the other levels have no underscores
static const std::string TEMP_LEVEL_ID = "_LastJoinedServer";

std::string LevelStorageSource::getTempLevelId(int copyNumber) {
    return copyNumber == 1 ? TEMP_LEVEL_ID : TEMP_LEVEL_ID + std::to_string(copyNumber);
}

bool LevelStorageSource::isTempLevelId(const std::string& levelId) {
    return levelId.compare(0, TEMP_LEVEL_ID.length(), TEMP_LEVEL_ID) == 0;
}

std::string LevelStorageSource::createUniqueLevelId(const std::string& levelName) {
    std::string id;
    // The other characters are not safe in folder names on every platform
    for (char c : levelName)
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-') id += c;
    id = Util::stringTrim(id);
    if (id.empty()) id = "world";
    while (!isNewLevelIdAcceptable(id))
        id += "-";
    return id;
}
