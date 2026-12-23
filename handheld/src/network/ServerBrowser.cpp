#include "ServerBrowser.h"

ServerBrowser::ServerBrowser(IRakNetInstance& network, const std::vector<ExternalServer>& saved) : network(network) {
    for (const ExternalServer& server : saved)
        savedServers.push_back({server, HostLookup(server.address, server.port)});
}

void ServerBrowser::tick() {
    if (ticks++ % 20 != 0) return;
    for (const SavedServer& saved : savedServers)
        if (const RakNet::SystemAddress* address = saved.lookup.getAddress()) network.pingHost(*address);
}

const PingedCompatibleServer* ServerBrowser::getAnswer(const SavedServer& saved) const {
    const RakNet::SystemAddress* address = saved.lookup.getAddress();
    if (!address) return nullptr;
    // Hidden servers answer without a name
    for (const PingedCompatibleServer& server : network.getServerList())
        if (server.address == *address && server.name.GetLength() > 0) return &server;
    return nullptr;
}

ServerList ServerBrowser::getLanServers() const {
    ServerList result;
    for (const PingedCompatibleServer& server : network.getServerList()) {
        bool isSaved = false;
        for (const SavedServer& saved : savedServers)
            isSaved |= getAnswer(saved) == &server;
        if (!isSaved && server.name.GetLength() > 0) result.push_back(server);
    }
    return result;
}
