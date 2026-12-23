#ifndef NET_MINECRAFT_WORLD_ITEM__MonsterPlacerItem_H__
#define NET_MINECRAFT_WORLD_ITEM__MonsterPlacerItem_H__

#include "Item.h"

class Mob;
class Vec3;

// Spawn eggs, from 0.12: the aux value is the type of the mob
class MonsterPlacerItem : public Item
{
    using super = Item;

public:
    struct Egg {
        int mobType;
        // As in the item.monsterPlacer.entity.<name>.name texts
        const char* name;
    };
    // In the order of their icons in gui/items.png
    static const Egg Eggs[];
    static const int NumEggs;

    MonsterPlacerItem(int id);

    int getIcon(int auxValue) override;
    std::string getDescriptionId(const ItemInstance* instance) const override;

    bool useOn(
        ItemInstance* itemInstance, Player* player, Level* level, int x, int y, int z, int face, float clickX,
        float clickY, float clickZ
    ) override;

private:
    static int findEgg(int mobType);
    static Mob* spawnMobAt(Level* level, int mobType, const Vec3& pos, const Vec3& player);
};

#endif /* NET_MINECRAFT_WORLD_ITEM__MonsterPlacerItem_H__ */
