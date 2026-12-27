#include "WorldInfoPacket.h"

#include <chrono>
#include <utility>

#include "../../world/level/LevelSettings.h"

namespace {

// Two empty strings and the numbers take at least so much
constexpr int LeastPlayerBytes = 4 + 2 + 3;
constexpr int LeastBanBytes = 2 + 4;
constexpr unsigned char OldClient = 1, NeedsPassword = 2;

int toDays(const std::chrono::year_month_day& date) {
    return date.ok() ? std::chrono::sys_days(date).time_since_epoch().count() : 0;
}

std::chrono::year_month_day fromDays(int days) {
    if (days <= 0) return {};
    return std::chrono::sys_days(std::chrono::days(days));
}

} // namespace

void WorldInfoPacket::write(RakNet::BitStream* bitStream) {
    bitStream->Write(MinecraftPackets::getMessageId(PACKET_WORLDINFO));
    PacketUtil::writeText(info.name, bitStream);
    bitStream->Write(static_cast<unsigned char>(info.gameType));
    bitStream->Write(info.rules);
    bitStream->Write(static_cast<unsigned short>(info.maxPlayers));

    bitStream->Write(static_cast<unsigned short>(info.players.size()));
    for (const WorldPlayer& player : info.players) {
        bitStream->Write(player.id);
        PacketUtil::writeText(player.name, bitStream);
        bitStream->Write(static_cast<unsigned char>(player.role));
        bitStream->Write(static_cast<signed char>(player.ownGameType));
        bitStream->Write(
            static_cast<unsigned char>(
                (player.isOldClient ? OldClient : 0) | (player.needsPassword ? NeedsPassword : 0)
            )
        );
    }
    bitStream->Write(static_cast<unsigned short>(info.bans.size()));
    for (const BannedPlayer& ban : info.bans) {
        PacketUtil::writeText(ban.name, bitStream);
        bitStream->Write(toDays(ban.date));
    }
}

void WorldInfoPacket::read(RakNet::BitStream* bitStream) {
    info = WorldInfo();
    unsigned char gameType = 0;
    unsigned short maxPlayers = 0, players = 0, bans = 0;
    info.name = PacketUtil::readText(bitStream);
    bitStream->Read(gameType);
    bitStream->Read(info.rules);
    bitStream->Read(maxPlayers);
    info.gameType = LevelSettings::validateGameType(gameType);
    info.maxPlayers = maxPlayers;

    bitStream->Read(players);
    for (int i = PacketUtil::countThatFits(players, bitStream, LeastPlayerBytes); i > 0; --i) {
        WorldPlayer player;
        unsigned char role = 0, flags = 0;
        signed char ownGameType = GameType::Undefined;
        bitStream->Read(player.id);
        player.name = PacketUtil::readText(bitStream);
        bitStream->Read(role);
        bitStream->Read(ownGameType);
        bitStream->Read(flags);
        player.role = role <= static_cast<int>(PlayerRole::Host) ? static_cast<PlayerRole>(role) : PlayerRole::Guest;
        player.ownGameType =
            ownGameType == GameType::Undefined ? GameType::Undefined : LevelSettings::validateGameType(ownGameType);
        player.isOldClient = (flags & OldClient) != 0;
        player.needsPassword = (flags & NeedsPassword) != 0;
        info.players.push_back(std::move(player));
    }

    bitStream->Read(bans);
    for (int i = PacketUtil::countThatFits(bans, bitStream, LeastBanBytes); i > 0; --i) {
        BannedPlayer ban;
        int days = 0;
        ban.name = PacketUtil::readText(bitStream);
        bitStream->Read(days);
        ban.date = fromDays(days);
        info.bans.push_back(std::move(ban));
    }
}
