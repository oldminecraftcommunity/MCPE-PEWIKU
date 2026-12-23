#ifndef NET_MINECRAFT_WORLD_LEVEL__ArgumentsSettings_H__
#define NET_MINECRAFT_WORLD_LEVEL__ArgumentsSettings_H__

#include <string>
#include "PropertiesFile.h"

// The command line of a dedicated server: `--name value`
class ArgumentsSettings
{
public:
    ArgumentsSettings(int numArguments, char** arguments);

    const std::string& getExternalPath() const { return externalPath; }
    const std::string& getCachePath() const { return cachePath; }
    const std::string& getServerKey() const { return serverKey; }
    bool getShowHelp() const { return showHelp; }
    /// The other arguments, see ServerSettings
    const Properties& getServerSettings() const { return serverSettings; }

private:
    std::string externalPath;
    std::string cachePath;
    std::string serverKey;
    bool showHelp;
    Properties serverSettings;
};

#endif
