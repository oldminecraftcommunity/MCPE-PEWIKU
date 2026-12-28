#ifndef _MINECRAFT_NETWORK_CLIENTSIDENETWORKHANDLER_H_
#define _MINECRAFT_NETWORK_CLIENTSIDENETWORKHANDLER_H_

#include "DisconnectReason.h"
#include "NetEventCallback.h"
#include "password/PasswordPrompt.h"
#include <raknet/RakNetTypes.h>
#include "../client/multiplayer/GuestWorld.h"
#include "../world/level/LevelConstants.h"

#include <memory>
#include <optional>
#include <vector>

class Minecraft;
class Level;
class IRakNetInstance;

struct SBufferedBlockUpdate {
    int x, z;
    unsigned char y;
    unsigned char blockId;
    unsigned char blockData;
    bool setData;
};
using BlockUpdateList = std::vector<SBufferedBlockUpdate>;

struct IntPair {
    int x, y;
};

class ClientSideNetworkHandler : public NetEventCallback
{
public:
    ClientSideNetworkHandler(Minecraft* minecraft, IRakNetInstance* raknetInstance);
    ~ClientSideNetworkHandler() override;

    void levelGenerated(Level* level) override;
    void tick() override { passwordPrompt.tick(); }

    void onConnect(const RakNet::RakNetGUID& hostGuid) override;
    void onUnableToConnect() override;
    void onDisconnect(const RakNet::RakNetGUID& guid) override;

    void handle(const RakNet::RakNetGUID& source, LoginStatusPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, StartGamePacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, MessagePacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, SetTimePacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, AddItemEntityPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, AddPaintingPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, TakeItemEntityPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, AddEntityPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, AddMobPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, AddPlayerPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, RemoveEntityPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, RemovePlayerPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, MovePlayerPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, MoveEntityPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, UpdateBlockPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, ExplodePacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, LevelEventPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, TileEventPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, EntityEventPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, SetEntityLinkPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, ChunkDataPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, PlayerEquipmentPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, PlayerArmorEquipmentPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, InteractPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, SetEntityDataPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, SetEntityMotionPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, SetHealthPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, SetSpawnPositionPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, AnimatePacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, UseItemPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, HurtArmorPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, RespawnPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, ContainerOpenPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, ContainerClosePacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, ContainerSetContentPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, ContainerSetSlotPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, ContainerSetDataPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, ChatPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, AdventureSettingsPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, EntityDataPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, DisconnectReasonPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, PasswordRequestPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, WorldInfoPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, WorldNoticePacket* packet) override;

    bool getNearChunkProgress(int& received, int& total) const override;
    WorldSettings* getWorldSettings() override { return world.get(); }
    WorldPlayers* getWorldPlayers() override { return world.get(); }
    PasswordPrompt* getPasswordPrompt() override { return &passwordPrompt; }

private:
    void requestChunks();
    void arrangeRequestChunkOrder();

    bool isChunkLoaded(int x, int z);
    bool areAllChunksLoaded();
    void clearChunksLoaded();
    void applyBufferedBlockUpdates(int chunkX, int chunkZ);

private:
    Minecraft* minecraft;
    Level* level = nullptr;
    IRakNetInstance* raknetInstance;
    RakNet::RakPeerInterface* rakPeer;

    RakNet::RakNetGUID serverGuid;

    BlockUpdateList bufferedBlockUpdates;
    int chunksReceived = 0;

    static constexpr int NumRequestChunks = CHUNK_CACHE_WIDTH * CHUNK_CACHE_WIDTH;
    // One request at a time costs a round trip per chunk
    static constexpr int MaxChunkRequestsInFlight = 32;

    int requestNextChunkIndex = 0;
    IntPair requestNextChunkIndexList[NumRequestChunks];
    bool chunksLoaded[NumRequestChunks];

    bool isHealthReceived = false;

    // Once the level is there
    std::unique_ptr<GuestWorld> world;
    PasswordPrompt passwordPrompt;
    // From the host, before it closes the connection
    std::optional<DisconnectReason> disconnectReason;
};

#endif
