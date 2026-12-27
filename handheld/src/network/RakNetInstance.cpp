#include "RakNetInstance.h"

#include <algorithm>

#include "Packet.h"
#include "NetEventCallback.h"
#include <raknet/RakPeerInterface.h>
#include <raknet/BitStream.h>
#include <raknet/MessageIdentifiers.h>
#include <raknet/GetTime.h>
#include "../AppConstants.h"

#include "../platform/log.h"
#include "../util/Profiler.h"

#define APP_IDENTIFIER "MCCPP;" APP_VERSION_STRING ";"
#define APP_IDENTIFIER_MINECON "MCCPP;MINECON;"

RakNetInstance::RakNetInstance() : rakPeer(nullptr), _isServer(false), _isLoggedIn(false) {
    rakPeer = RakNet::RakPeerInterface::GetInstance();
    rakPeer->SetTimeoutTime(20000, RakNet::UNASSIGNED_SYSTEM_ADDRESS);
    rakPeer->SetOccasionalPing(true);
}

RakNetInstance::~RakNetInstance() {
    if (rakPeer) {
        rakPeer->Shutdown(100, 0);
        RakNet::RakPeerInterface::DestroyInstance(rakPeer);
        rakPeer = nullptr;
    }
}

bool RakNetInstance::host(const std::string& localName, int port, int maxConnections /* = 4 */) {
    if (rakPeer->IsActive()) {
        rakPeer->Shutdown(500);
    }
    heldBack.clear();

    RakNet::SocketDescriptor socket(static_cast<unsigned short>(port), nullptr);
    socket.socketFamily = AF_INET;

    const auto connections = static_cast<unsigned short>(maxConnections);
    rakPeer->SetMaximumIncomingConnections(connections);
    RakNet::StartupResult result = rakPeer->Startup(connections, &socket, 1);

    _isServer = true;
    isPingingForServers = false;

    return (result == RakNet::RAKNET_STARTED);
}

void RakNetInstance::announceServer(const std::string& localName, int players, int maxPlayers) {
    if (_isServer && rakPeer->IsActive()) {
        RakNet::RakString connectionData;

        connectionData += APP_IDENTIFIER;
        connectionData += localName.c_str();

        RakNet::BitStream bitStream;
        bitStream.Write(connectionData);
        // Older clients read only the name
        bitStream.Write((unsigned short)players);
        bitStream.Write((unsigned short)maxPlayers);
        rakPeer->SetOfflinePingResponse((const char*)bitStream.GetData(), bitStream.GetNumberOfBytesUsed());
    }
}

bool RakNetInstance::connect(const char* host, int port) {
    _isLoggedIn = false;
    RakNet::StartupResult result;

    RakNet::SocketDescriptor socket(0, nullptr);
    socket.socketFamily = AF_INET;

    if (rakPeer->IsActive()) {
        rakPeer->Shutdown(500);
    }

    result = rakPeer->Startup(4, &socket, 1);

    _isServer = false;
    isPingingForServers = false;

    if (result == RakNet::RAKNET_STARTED) {
        RakNet::ConnectionAttemptResult connectResult =
            rakPeer->Connect(host, static_cast<unsigned short>(port), nullptr, 0, nullptr, 0, 12, 500, 0);

        return (connectResult == RakNet::CONNECTION_ATTEMPT_STARTED);
    }

    return false;
}

void RakNetInstance::disconnect() {
    if (rakPeer->IsActive()) {
        rakPeer->Shutdown(500);
    }
    _isLoggedIn = false;
    _isServer = false;
    isPingingForServers = false;
}

void RakNetInstance::pingForHosts(int basePort) {
    if (!rakPeer->IsActive()) {
        RakNet::SocketDescriptor socket(0, nullptr);
        rakPeer->Startup(4, &socket, 1);
    }

    isPingingForServers = true;
    pingPort = basePort;
    lastPingTime = RakNet::GetTimeMS();

    for (int i = 0; i < 4; ++i)
        rakPeer->Ping("255.255.255.255", static_cast<unsigned short>(basePort + i), true);
}

void RakNetInstance::pingHost(const RakNet::SystemAddress& address) {
    // A full server answers too
    if (rakPeer->IsActive()) rakPeer->Ping(address.ToString(false), address.GetPort(), false);
}

void RakNetInstance::stopPingForHosts() {
    if (isPingingForServers) {
        rakPeer->Shutdown(0);
        isPingingForServers = false;
    }
}

const ServerList& RakNetInstance::getServerList() {
    return availableServers;
}

void RakNetInstance::clearServerList() {
    availableServers.clear();
    /*
    for (int i = 0; i < 20; ++i) {
        PingedCompatibleServer ps;
        ps.isSpecial = false;
        ps.name = "Fake-Real";
        ps.address.FromString("192.168.1.236|19132");
        availableServers.push_back(ps);
    }
    */
}

RakNet::RakPeerInterface* RakNetInstance::getPeer() {
    return rakPeer;
}

bool RakNetInstance::isProbablyBroken() {
    return rakPeer->errorState < -100;
}
void RakNetInstance::resetIsBroken() {
    rakPeer->errorState = 0;
}

bool RakNetInstance::isMyLocalGuid(const RakNet::RakNetGUID& guid) {
    return rakPeer->IsActive() && rakPeer->GetMyGUID() == guid;
}

void RakNetInstance::runEvents(NetEventCallback* callback) {
    PROFILE_ZONE("network");
    RakNet::Packet* currentEvent;

    while ((currentEvent = rakPeer->Receive()) != nullptr) {
        int packetId = currentEvent->data[0];
        int length = currentEvent->length;

        RakNet::BitStream activeBitStream(currentEvent->data + 1, length - 1, false);

        if (callback) {
            if (packetId < ID_USER_PACKET_ENUM) {
                switch (packetId) {
                case ID_NEW_INCOMING_CONNECTION: callback->onNewClient(currentEvent->guid); break;
                case ID_CONNECTION_REQUEST_ACCEPTED:
                    serverGuid = currentEvent->guid;
                    callback->onConnect(currentEvent->guid);
                    break;
                case ID_CONNECTION_ATTEMPT_FAILED: callback->onUnableToConnect(); break;
                case ID_DISCONNECTION_NOTIFICATION:
                case ID_CONNECTION_LOST: callback->onDisconnect(currentEvent->guid); break;
                case ID_UNCONNECTED_PONG: {
                    RakNet::TimeMS time;
                    RakNet::RakString data;
                    activeBitStream.Read(time);
                    activeBitStream.Read(data);

                    int index = handleUnconnectedPong(data, currentEvent, APP_IDENTIFIER, false);
                    if (index < 0) {
                        // Check if it's an official Mojang MineCon server
                        index = handleUnconnectedPong(data, currentEvent, APP_IDENTIFIER_MINECON, true);
                        if (index >= 0) availableServers[index].isSpecial = true;
                    }
                    if (index >= 0) {
                        PingedCompatibleServer& server = availableServers[index];
                        server.latency = (int)(RakNet::GetTimeMS() - time);
                        unsigned short players, maxPlayers;
                        if (activeBitStream.Read(players) && activeBitStream.Read(maxPlayers)) {
                            server.players = players;
                            server.maxPlayers = maxPlayers;
                        }
                    }
                } break;
                }
            } else {
                if (_isServer || _isLoggedIn || MinecraftPackets::isForEntry(packetId)) {

                    if (Packet* packet = MinecraftPackets::createPacket(packetId)) {
                        packet->read(&activeBitStream);
                        packet->handle(currentEvent->guid, callback);
                        delete packet;
                    }
                }
            }
        }

        rakPeer->DeallocatePacket(currentEvent);
        //delete activeBitStream;
    }

    if (isPingingForServers) {
        if (RakNet::GetTimeMS() - lastPingTime > 1000) {
            // remove servers that hasn't responded for a while
            ServerList::iterator it = availableServers.begin();
            for (; it != availableServers.end();) {
                if (RakNet::GetTimeMS() - it->pingTime > 3000) {
                    it = availableServers.erase(it);
                } else {
                    ++it;
                }
            }

            pingForHosts(pingPort);
        }
    }
}

void RakNetInstance::send(Packet& packet) {
    if (_isServer)
        sendToOthers(RakNet::UNASSIGNED_RAKNET_GUID, packet);
    else
        send(serverGuid, packet);
}

void RakNetInstance::sendToOthers(const RakNet::RakNetGUID& guid, Packet& packet) {
    RakNet::BitStream bitStream;
    packet.write(&bitStream);
    if (heldBack.empty()) {
        rakPeer->Send(&bitStream, packet.priority, packet.reliability, packet.channel, guid, true);
        return;
    }

    DataStructures::List<RakNet::SystemAddress> addresses;
    DataStructures::List<RakNet::RakNetGUID> guests;
    rakPeer->GetSystemList(addresses, guests);
    for (unsigned int i = 0; i < guests.Size(); ++i) {
        const RakNet::RakNetGUID& guest = guests[i];
        if (guest != guid && std::find(heldBack.begin(), heldBack.end(), guest) == heldBack.end())
            rakPeer->Send(&bitStream, packet.priority, packet.reliability, packet.channel, guest, false);
    }
}

void RakNetInstance::holdBack(const RakNet::RakNetGUID& guid) {
    heldBack.push_back(guid);
}

void RakNetInstance::letIn(const RakNet::RakNetGUID& guid) {
    std::erase(heldBack, guid);
}

void RakNetInstance::send(const RakNet::RakNetGUID& guid, Packet& packet) {
    RakNet::BitStream bitStream;
    packet.write(&bitStream);
    rakPeer->Send(&bitStream, packet.priority, packet.reliability, packet.channel, guid, false);
}

void RakNetInstance::send(Packet* packet) {
    send(*packet);
    delete packet;
}

void RakNetInstance::send(const RakNet::RakNetGUID& guid, Packet* packet) {
    send(guid, *packet);
    delete packet;
}

int RakNetInstance::handleUnconnectedPong(
    const RakNet::RakString& data, const RakNet::Packet* p, const char* appid, bool insertAtBeginning
) {
    RakNet::RakString appIdentifier(appid);
    const auto length = static_cast<unsigned int>(data.GetLength());
    const auto idLength = static_cast<unsigned int>(appIdentifier.GetLength());
    // This weird code is a result of RakString.Find being pretty useless
    bool emptyNameOrLonger = length >= idLength;

    if (!emptyNameOrLonger || appIdentifier.StrCmp(data.SubStr(0, idLength)) != 0) return -1;

    for (unsigned int i = 0; i < availableServers.size(); i++) {
        if (availableServers[i].address == p->systemAddress) {
            availableServers[i].pingTime = RakNet::GetTimeMS();

            bool emptyName = length == idLength;
            if (emptyName)
                availableServers[i].name = "";
            else {
                availableServers[i].name = data.SubStr(idLength, length - idLength);
            }
            return i;
        }
    }
    PingedCompatibleServer server;
    server.address = p->systemAddress;
    server.pingTime = RakNet::GetTimeMS();
    server.isSpecial = false;
    server.name = data.SubStr(idLength, length - idLength);

    if (insertAtBeginning) {
        availableServers.insert(availableServers.begin(), server);
        return 0;
    } else {
        availableServers.push_back(server);
        return static_cast<int>(availableServers.size()) - 1;
    }
}

void RakNetInstance::setIsLoggedIn(bool status) {
    _isLoggedIn = status;
}
