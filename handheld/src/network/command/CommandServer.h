#ifndef COMMANDSERVER_H__
#define COMMANDSERVER_H__

#include <string>
#include <vector>

#ifdef WIN32
#include <WinSock2.h>
using SocketHandle = SOCKET;
constexpr SocketHandle InvalidSocket = INVALID_SOCKET;
#else
#include <sys/socket.h>
#include <netinet/in.h>
using SocketHandle = int;
constexpr SocketHandle InvalidSocket = -1;
#endif

#include "CommandText.h"
#include "../../world/PosTranslator.h"
#include "../../world/Pos.h"

class Minecraft;
class Packet;
class CameraEntity;

class ConnectedClient
{
public:
    ConnectedClient(SocketHandle socketFd) : socket(socketFd), lastPoll_blockHit(0) {}

    SocketHandle socket;
    LineBuffer input;

    int lastPoll_blockHit;
};

class CommandServer
{
public:
    CommandServer(Minecraft* mc);
    ~CommandServer();

    bool init(short port);
    void tick();
    //void update();
private:
    std::string parse(ConnectedClient& client, const std::string& s);
    void _close();

    void _updateAccept();
    void _updateClients();
    // return true if client is in error/should be removed, false if not
    bool _updateClient(ConnectedClient& client);

    bool handleCheckpoint(bool doRestore);

    void dispatchPacket(Packet& p);
    std::string handleEventPollMessage(ConnectedClient& client, const std::string& cmd);
    std::string handleSetSetting(const std::string& setting, int value);

    bool inited = false;
    SocketHandle serverSocket = InvalidSocket;
    struct sockaddr_in serverAddress;

    Minecraft* mc;
    OffsetPosTranslator apiPosTranslate;

    static constexpr int RestoreHeight = 48;
    unsigned char* restoreBuffer = nullptr;
    Pos restorePos;

    CameraEntity* camera;

    std::vector<ConnectedClient> clients;

    static const std::string Ok;
    static const std::string Fail;
};

#endif /*COMMANDSERVER_H__*/
