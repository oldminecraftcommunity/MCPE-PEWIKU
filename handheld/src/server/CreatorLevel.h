#ifndef NET_MINECRAFT_WORLD_LEVEL__CreatorLevel_H__
#define NET_MINECRAFT_WORLD_LEVEL__CreatorLevel_H__

#include "../world/level/Level.h"

class CreatorLevel : public Level
{
    using super = Level;

public:
    CreatorLevel(
        LevelStorage* levelStorage, const std::string& levelName, const LevelSettings& settings, int generatorVersion,
        Dimension* fixedDimension = nullptr
    );

    void tick() override;
};

#endif /* NET_MINECRAFT_WORLD_LEVEL__CreatorLevel_H__ */
