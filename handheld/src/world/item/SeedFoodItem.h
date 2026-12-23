#ifndef NET_MINECRAFT_WORLD_ITEM__SeedFoodItem_H__
#define NET_MINECRAFT_WORLD_ITEM__SeedFoodItem_H__

#include "FoodItem.h"
#include "SeedItem.h"

// Food that is also planted, as carrots and potatoes are
class SeedFoodItem : public FoodItem
{
    using super = FoodItem;

public:
    SeedFoodItem(int id, int nutrition, int crop, int land) : super(id, nutrition, false), crop(crop), land(land) {}

    bool useOn(
        ItemInstance* itemInstance, Player* player, Level* level, int x, int y, int z, int face, float clickX,
        float clickY, float clickZ
    ) override {
        return SeedItem::plant(itemInstance, level, x, y, z, face, crop, land);
    }

private:
    int crop;
    int land;
};

#endif /* NET_MINECRAFT_WORLD_ITEM__SeedFoodItem_H__ */
