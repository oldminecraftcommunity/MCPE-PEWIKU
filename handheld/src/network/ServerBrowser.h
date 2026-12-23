#pragma once

#include "ExternalServerFile.h"
#include "HostLookup.h"
#include "RakNetInstance.h"

// The servers one can join: those that answer in the local network and the saved ones
class ServerBrowser
{
public:
    struct SavedServer {
        ExternalServer server;
        HostLookup lookup;
    };

    ServerBrowser(IRakNetInstance& network, const std::vector<ExternalServer>& saved);

    void tick();

    const std::vector<SavedServer>& getSavedServers() const { return savedServers; }
    // The last answer of a saved server, null while it is silent
    const PingedCompatibleServer* getAnswer(const SavedServer& server) const;
    ServerList getLanServers() const;

private:
    IRakNetInstance& network;
    std::vector<SavedServer> savedServers;
    int ticks = 0;
};
