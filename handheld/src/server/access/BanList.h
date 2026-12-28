#pragma once

#include <string>
#include <vector>

#include "../../world/settings/WorldPlayers.h"
#include "../../util/ListFile.h"

// bans.txt: who may not enter. A line is `2026-12-27 1234567 Steve`, or only the name when it is written by hand
class BanList
{
public:
    explicit BanList(const std::string& folder);

    /// False when the file is the same as it was
    bool reload();
    /// @param clientId The number of the device, 0 if it is not known
    void add(const std::string& name, int clientId = 0);
    /// @param clientId Takes away the bans of this device too, if it is not 0
    void remove(const std::string& name, int clientId = 0);
    /// The name or the device is enough
    bool has(const std::string& name, int clientId) const;
    std::vector<BannedPlayer> getPlayers() const;

private:
    struct Ban {
        BannedPlayer player;
        int clientId = 0;
    };

    static Ban parse(const std::string& line);
    static std::string format(const Ban& ban);
    static bool isOf(const Ban& ban, const std::string& foldedName, int clientId);
    void save();

    ListFile file;
    std::vector<Ban> bans;
};
