#pragma once

#include "../AppPlatform.h"

// The dedicated server has no window: only the console and the files of the data folder next to it
class ServerPlatform : public AppPlatform
{
public:
    ServerPlatform();
    ~ServerPlatform() override;

    BinaryBlob readAssetFile(const std::string& filename) override;

private:
    const std::string dataFolder;
    // The code page of the console before the server
    unsigned int consoleCodePage;
};
