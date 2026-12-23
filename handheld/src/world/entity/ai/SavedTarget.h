#ifndef NET_MINECRAFT_WORLD_ENTITY_AI__SavedTarget_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI__SavedTarget_H__

#include <string>

#include "../../phys/Vec3.h"

class CompoundTag;
class Level;
class Mob;

// Finds the target of a mob again after a restart. Entity ids are new each time,
// so a player is known by the name, and a mob by its kind and place
class SavedTarget
{
public:
    SavedTarget();
    explicit SavedTarget(Mob& target);

    void save(CompoundTag& tag) const;
    void load(const CompoundTag& tag);

    bool isEmpty() const;
    // A player may join later; a mob is there at once or never
    bool isPlayer() const;
    Mob* find(Mob* mob) const;

private:
    std::string playerName;
    int mobType;
    Vec3 place;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI__SavedTarget_H__*/
