#include "ArgumentsSettings.h"
#include "../util/StringUtils.h"

ArgumentsSettings::ArgumentsSettings(int numArguments, char** arguments)
    : externalPath("."), cachePath("."), showHelp(false) {
    for (int i = 1; i < numArguments; ++i) {
        std::string name = arguments[i];
        if (Util::startsWith(name, "--")) name.erase(0, 2);
        if (name == "help") {
            showHelp = true;
            continue;
        }

        const std::string value = i + 1 < numArguments ? arguments[++i] : "";
        if (name == "externalpath")
            externalPath = value;
        else if (name == "cachepath")
            cachePath = value;
        else if (name == "serverkey")
            serverKey = value;
        else
            serverSettings.push_back({name, value});
    }
}
