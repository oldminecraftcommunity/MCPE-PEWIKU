#ifndef NET_MINECRAFT_WORLD_LEVEL__ServerLevel_H__
#define NET_MINECRAFT_WORLD_LEVEL__ServerLevel_H__

#include "../world/level/Level.h"

class ServerLevel : public Level
{
    using super = Level;

public:
    ServerLevel(
        LevelStorage* levelStorage, const std::string& levelName, const LevelSettings& settings, int generatorVersion,
        Dimension* fixedDimension = nullptr
    );

    void updateSleepingPlayerList() override;
    void awakenAllPlayers();
    bool allPlayersSleeping();
    void tick() override;

protected:
    bool allPlayersAreSleeping;
};

#endif /* NET_MINECRAFT_WORLD_LEVEL__ServerLevel_H__ */
