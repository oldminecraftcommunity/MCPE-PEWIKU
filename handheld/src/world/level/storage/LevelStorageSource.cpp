#include "LevelStorageSource.h"
#include "../../../util/StringUtils.h"

const std::string LevelStorageSource::TempLevelId = "_LastJoinedServer";

std::string LevelStorageSource::createUniqueLevelId(const std::string& levelName) {
	std::string id;
	// The other characters are not safe in folder names on every platform
	for (char c : levelName)
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-')
			id += c;
	id = Util::stringTrim(id);
	if (id.empty())
		id = "world";
	while (!isNewLevelIdAcceptable(id))
		id += "-";
	return id;
}
