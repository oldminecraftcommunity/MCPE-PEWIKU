#ifndef _MINECRAFT_NETWORK_RAKNETINSTANCE_H_
#define _MINECRAFT_NETWORK_RAKNETINSTANCE_H_

#include <vector>
#include <string>
#include <raknet/RakNetTypes.h>
#include <raknet/RakString.h>

namespace RakNet {
class RakPeerInterface;
}

class Packet;
class NetEventCallback;

struct PingedCompatibleServer {
    RakNet::RakString name;
    RakNet::SystemAddress address;
    RakNet::TimeMS pingTime;
    bool isSpecial;
    int latency = 0; // ms
    // -1 when the server does not tell them
    int players = -1;
    int maxPlayers = -1;
};
using ServerList = std::vector<PingedCompatibleServer>;

class IRakNetInstance
{
public:
    virtual ~IRakNetInstance() = default;

    virtual bool host(const std::string& localName, int port, int maxConnections = 4) { return false; }
    virtual bool connect(const char* host, int port) { return false; }
    virtual void setIsLoggedIn(bool status) {}

    virtual void pingForHosts(int port) {}
    virtual void stopPingForHosts() {}
    virtual void pingHost(const RakNet::SystemAddress& address) {}
    virtual const ServerList& getServerList() {
        static ServerList l;
        return l;
    }
    virtual void clearServerList() {}

    virtual void disconnect() {}

    virtual void announceServer(const std::string& localName, int players, int maxPlayers) {}

    virtual RakNet::RakPeerInterface* getPeer() { return nullptr; }
    virtual bool isMyLocalGuid(const RakNet::RakNetGUID& guid) { return true; }

    virtual void runEvents(NetEventCallback* callback) {}

    virtual void send(Packet& packet) {}
    virtual void send(const RakNet::RakNetGUID& guid, Packet& packet) {}

    // @attn: Those delete the packet
    virtual void send(Packet* packet) {}
    virtual void send(const RakNet::RakNetGUID& guid, Packet* packet) {}

    // Packets for everyone do not go to a guest who is not in the world yet
    virtual void holdBack(const RakNet::RakNetGUID& guid) {}
    virtual void letIn(const RakNet::RakNetGUID& guid) {}
    /// To everyone but one guest
    virtual void sendToOthers(const RakNet::RakNetGUID& guid, Packet& packet) {}

    virtual bool isServer() { return true; }
    virtual bool isProbablyBroken() { return false; }
    virtual void resetIsBroken() {}
};

class RakNetInstance : public IRakNetInstance
{
public:
    RakNetInstance();
    ~RakNetInstance() override;

    bool host(const std::string& localName, int port, int maxConnections = 4) override;
    bool connect(const char* host, int port) override;
    void setIsLoggedIn(bool status) override;

    void pingForHosts(int basePort) override;
    void stopPingForHosts() override;
    void pingHost(const RakNet::SystemAddress& address) override;
    const ServerList& getServerList() override;
    void clearServerList() override;

    void disconnect() override;

    void announceServer(const std::string& localName, int players, int maxPlayers) override;

    RakNet::RakPeerInterface* getPeer() override;
    bool isMyLocalGuid(const RakNet::RakNetGUID& guid) override;

    void runEvents(NetEventCallback* callback) override;

    void send(Packet& packet) override;
    void send(const RakNet::RakNetGUID& guid, Packet& packet) override;

    // @attn: Those delete the packet
    void send(Packet* packet) override;
    void send(const RakNet::RakNetGUID& guid, Packet* packet) override;

    void holdBack(const RakNet::RakNetGUID& guid) override;
    void letIn(const RakNet::RakNetGUID& guid) override;
    void sendToOthers(const RakNet::RakNetGUID& guid, Packet& packet) override;

    bool isServer() override { return _isServer; }
    bool isProbablyBroken() override;
    void resetIsBroken() override;

private:
    int handleUnconnectedPong(
        const RakNet::RakString& data, const RakNet::Packet*, const char* appid, bool insertAtBeginning
    );

    RakNet::RakPeerInterface* rakPeer;
    RakNet::RakNetGUID serverGuid;
    std::vector<RakNet::RakNetGUID> heldBack;

    ServerList availableServers;
    bool isPingingForServers = false;
    int pingPort = 0;
    RakNet::TimeMS lastPingTime = 0;

    bool _isServer;
    bool _isLoggedIn;
};

#endif /*_MINECRAFT_NETWORK_RAKNETINSTANCE_H_*/
