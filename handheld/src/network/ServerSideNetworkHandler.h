#ifndef _MINECRAFT_NETWORK_SERVERSIDENETWORKHANDLER_H_
#define _MINECRAFT_NETWORK_SERVERSIDENETWORKHANDLER_H_

#include "NetEventCallback.h"
#include "GuestFeatures.h"
#include <raknet/RakNetTypes.h>
#include "../server/WorldHost.h"
#include "../server/access/EntryCheck.h"
#include "../server/access/WorldAccess.h"
#include "../world/level/LevelListener.h"
#include <memory>
#include <optional>
#include <vector>

class GameMode;
class HostWorld;
class Minecraft;
class Level;
class IRakNetInstance;
class Packet;
class Player;
class ServerPlayer;

class ServerSideNetworkHandler : public NetEventCallback, public LevelListener, private WorldHost
{
public:
    /// @param accessFolder Where bans, operators and passwords are, empty for the folder of the world
    ServerSideNetworkHandler(Minecraft* minecraft, IRakNetInstance* raknetInstance, std::string accessFolder);
    ~ServerSideNetworkHandler() override;

    void levelGenerated(Level* level) override;
    void tick() override;
    WorldSettings* getWorldSettings() override;
    WorldPlayers* getWorldPlayers() override;
    /// Takes the changes that were made in the files by hand
    void reloadFiles();

    void tileChanged(int x, int y, int z) override;
    void tileBrightnessChanged(int x, int y, int z) override { /* do nothing */ }
    virtual Packet* getAddPacketFromEntity(Entity* entity);
    void entityAdded(Entity* e) override;
    void entityRemoved(Entity* e) override;
    void levelEvent(Player* source, int type, int x, int y, int z, int data) override;
    void tileEvent(int x, int y, int z, int b0, int b1) override;
    void playerDied(Player& player, const DamageSource& source) override;

    void onNewClient(const RakNet::RakNetGUID& clientGuid) override;
    void onDisconnect(const RakNet::RakNetGUID& guid) override;

    void onReady_ClientGeneration(const RakNet::RakNetGUID& source);
    void onReady_RequestedChunks(const RakNet::RakNetGUID& source);

    void handle(const RakNet::RakNetGUID& source, LoginPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, ReadyPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, MovePlayerPacket* packet) override;
    //virtual void handle(const RakNet::RakNetGUID& source, PlaceBlockPacket* packet);
    void handle(const RakNet::RakNetGUID& source, RemoveBlockPacket* packet) override;
    //virtual void handle(const RakNet::RakNetGUID& source, ExplodePacket* packet);
    void handle(const RakNet::RakNetGUID& source, RequestChunkPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, PlayerEquipmentPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, PlayerArmorEquipmentPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, SetHealthPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, InteractPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, AnimatePacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, UseItemPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, EntityEventPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, PlayerActionPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, RespawnPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, DropItemPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, ContainerSetContentPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, ContainerSetSlotPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, ContainerClosePacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, MessagePacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, EntityDataPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, PasswordAnswerPacket* packet) override;
    void handle(const RakNet::RakNetGUID& source, WorldRequestPacket* packet) override;

    bool allowsIncomingConnections() { return _allowIncoming; }
    void allowIncomingConnections(bool doAllow);

    Player* popPendingPlayer(const RakNet::RakNetGUID& source);

private:
    // A guest who answers the questions of EntryCheck: at the entry, or in the game after becoming an operator
    struct Visitor {
        RakNet::RakNetGUID guid;
        GuestFeatures features;
        std::string name;
        int clientId;
        std::unique_ptr<EntryCheck> check = {};
    };

    // WorldHost
    std::string getServerName() const override;
    int getMaxPlayers() const override;
    WorldPlayer describe(const Player& player) const override;
    void updateGameType(Player& player) override;
    void sendInventory(Player& player) override;
    void disconnect(Player& player, DisconnectReason reason) override;
    void updateOperatorQuestion(Player& player) override;
    std::vector<const Player*> getReaders() const override;
    void tell(const Player* reader, const ChatLine& line) override;
    void tell(const Player* reader, const WorldNotice& notice) override;
    void tellGuests() override;

    void proceed(const RakNet::RakNetGUID& guid);
    void letIn(const Visitor& visitor, const EntryCheck& check);
    void refuse(const RakNet::RakNetGUID& guid, const GuestFeatures& features, DisconnectReason reason);
    void sendLoginStatus(const RakNet::RakNetGUID& guid, int status);
    // Saves its character
    void removeGuest(const RakNet::RakNetGUID& guid);
    void sendWorldInfo(const ServerPlayer& guest);

    void redistributePacket(Packet* packet, const RakNet::RakNetGUID& fromPlayer);
    /// @param source The player who says it, empty for a message of the game
    void displayGameMessage(const std::string& source, const std::string& message);
    // Updates the answer to the pings of the server lists
    void announce();

    Player* getPlayer(const RakNet::RakNetGUID& source);
    Player* createPlayer(const Visitor& visitor, const EntryCheck& check);
    // The same character enters again: the host may not know yet that its old connection is lost
    void disconnectCharacter(int characterId);
    // The players may be in different modes
    GameMode& getMode(const Player& player);
    void sendWholeInventory(Player& player);
    bool takesItemsOf(const Player& player) const;

private:
    Minecraft* minecraft;
    Level* level = nullptr;
    IRakNetInstance* raknetInstance;
    RakNet::RakPeerInterface* rakPeer;

    std::vector<Visitor> visitors;
    std::vector<Player*> _pendingPlayers;
    bool _allowIncoming;

    const std::string accessFolder;
    // Once the world is there
    std::optional<WorldAccess> access;
    std::unique_ptr<HostWorld> world;
    std::unique_ptr<GameMode> survivalMode, creativeMode;
};

#endif
