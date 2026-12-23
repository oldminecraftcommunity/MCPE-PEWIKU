#ifndef NET_MINECRAFT_SharedConstants_H__
#define NET_MINECRAFT_SharedConstants_H__

#include <string>

enum LevelGeneratorVersion {
    LGV_ORIGINAL = 0,
};

namespace SharedConstants {
inline constexpr int MajorVersion = 0;
inline constexpr int MinorVersion = 6;
inline constexpr int PatchVersion = 3;
inline constexpr int RevisionVersion = 0;
inline constexpr int IsBeta = 0;

// The packets are those of MCPE 0.8.1
inline constexpr int NetworkProtocolVersion = 14;
inline constexpr int NetworkProtocolLowestSupportedVersion = 13;
inline constexpr int GameProtocolVersion = 1;
inline constexpr int GameProtocolLowestSupportedVersion = 1;

inline constexpr int StorageVersion = 3;

inline constexpr int MaxChatLength = 160; // in characters

inline constexpr int TicksPerSecond = 20;

inline constexpr int GeneratorVersion = (int)LGV_ORIGINAL;

int getVersionCode();
int getVersionCode(int a, int b, int c, int d);
} // namespace SharedConstants

#endif /*NET_MINECRAFT_SharedConstants_H__*/
