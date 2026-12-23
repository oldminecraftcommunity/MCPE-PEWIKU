#ifndef NET_MINECRAFT_WORLD_ITEM__SeedItem_H__
#define NET_MINECRAFT_WORLD_ITEM__SeedItem_H__

#include "Item.h"

class SeedItem : public Item
{
    using super = Item;

public:
    SeedItem(int id, int resultId, int targetLand) : super(id), resultId(resultId), targetLand(targetLand) {}

    bool useOn(
        ItemInstance* itemInstance, Player* player, Level* level, int x, int y, int z, int face, float clickX,
        float clickY, float clickZ
    ) override {
        return plant(itemInstance, level, x, y, z, face, resultId, targetLand);
    }

    // Puts the crop on top of the land that was clicked
    static bool plant(ItemInstance* itemInstance, Level* level, int x, int y, int z, int face, int crop, int land) {
        if (face != 1) return false;
        //if (!player.mayBuild(x, y, z) || !player.mayBuild(x, y + 1, z)) return false;
        int targetType = level->getTile(x, y, z);
        if (targetType == land && level->isEmptyTile(x, y + 1, z)) {
            level->setTile(x, y + 1, z, crop);
            itemInstance->count--;
            return true;
        }
        return false;
    }

    bool isSeed() const override { return true; }

private:
    int resultId;
    int targetLand;
};

#endif /* NET_MINECRAFT_WORLD_ITEM__SeedItem_H__ */
