#ifndef NET_MINECRAFT_WORLD_ITEM__FlintAndSteelItem_H__
#define NET_MINECRAFT_WORLD_ITEM__FlintAndSteelItem_H__

#include "Item.h"

class FlintAndSteelItem : public Item
{
    using super = Item;

public:
    FlintAndSteelItem(int id);

    bool useOn(
        ItemInstance* instance, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY,
        float clickZ
    ) override;
};

#endif /*NET_MINECRAFT_WORLD_ITEM__FlintAndSteelItem_H__*/
