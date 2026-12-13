#ifndef NET_MINECRAFT_SharedConstants_H__
#define NET_MINECRAFT_SharedConstants_H__

#include <string>

enum LevelGeneratorVersion
{
	LGV_ORIGINAL = 0,
};



namespace SharedConstants
{
	const int MajorVersion = 0;
	const int MinorVersion = 6;
	const int PatchVersion = 3;
	const int RevisionVersion = 0;
	const int IsBeta = 0;

	// The packets are those of MCPE 0.8.1
	const int NetworkProtocolVersion = 14;
	const int NetworkProtocolLowestSupportedVersion = 13;
	const int GameProtocolVersion = 1;
	const int GameProtocolLowestSupportedVersion = 1;

	const int StorageVersion = 3;

	const int MaxChatLength = 160; // in characters
    
	const int TicksPerSecond = 20;

	const int GeneratorVersion = (int)LGV_ORIGINAL;

	int getVersionCode();
	int getVersionCode(int a, int b, int c, int d);
}

#endif /*NET_MINECRAFT_SharedConstants_H__*/
