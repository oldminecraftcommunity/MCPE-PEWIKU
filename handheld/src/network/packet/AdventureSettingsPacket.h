#ifndef NET_MINECRAFT_NETWORK_PACKET__AdventureSettingsPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__AdventureSettingsPacket_H__

#include "../Packet.h"
#include "../../world/Difficulty.h"
#include "../../world/level/Level.h"

class AdventureSettingsPacket : public Packet
{
public:
    enum Flags {
        WorldImmutable = 1,
        NoPvP = 2,
        NoPvM = 4,
        NoMvP = 8,
        StaticTime = 16,
        ShowNameTags = 32,
    };

    AdventureSettingsPacket() = default;

    AdventureSettingsPacket(const AdventureSettings& settings) : Packet(RELIABLE_ORDERED), flags(0) {
        set(WorldImmutable, settings.immutableWorld);
        set(NoPvP, settings.noPvP);
        set(NoPvM, settings.noPvM);
        set(NoMvP, settings.noMvP);
        set(StaticTime, !settings.doTickTime);
        set(ShowNameTags, settings.showNameTags);
    }

    AdventureSettingsPacket(const AdventureSettings& settings, int difficulty) : AdventureSettingsPacket(settings) {
        flags |= (difficulty + 1) << DifficultyShift;
    }

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_ADVENTURESETTINGS));
        bitStream->Write(flags);
    }

    void read(RakNet::BitStream* bitStream) override { bitStream->Read(flags); }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (AdventureSettingsPacket*)this);
    }

    void fillIn(AdventureSettings& adventureSettings) const {
        adventureSettings.immutableWorld = isSet(WorldImmutable);
        adventureSettings.noPvP = isSet(NoPvP);
        adventureSettings.noPvM = isSet(NoPvM);
        adventureSettings.noMvP = isSet(NoMvP);
        adventureSettings.doTickTime = !isSet(StaticTime);
        adventureSettings.showNameTags = isSet(ShowNameTags);
    }

    // Pewiku only: MCPE 0.8.1 does not send the difficulty and skips these bits
    bool hasDifficulty() const { return getDifficultyBits() > 0 && getDifficultyBits() <= Difficulty::NIGHTMARE + 1; }
    int getDifficulty() const { return getDifficultyBits() - 1; }

    unsigned int flags = 0;

    void set(Flags flag, bool status) { status ? set(flag) : clear(flag); }
    void set(Flags flag) { flags |= flag; }
    void toggle(Flags flag) { flags ^= flag; }
    void clear(Flags flag) { flags &= ~flag; }
    bool isSet(Flags flag) const { return (flags & flag) != 0; }

private:
    static constexpr int DifficultyShift = 8;
    int getDifficultyBits() const { return (flags >> DifficultyShift) & 7; }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__AdventureSettingsPacket_H__*/
