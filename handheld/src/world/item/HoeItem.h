#ifndef NET_MINECRAFT_WORLD_ITEM__HoeItem_H__
#define NET_MINECRAFT_WORLD_ITEM__HoeItem_H__

#include "Item.h"
class HoeItem : public Item
{
    using super = Item;

public:
    HoeItem(int id, Tier tier);
    bool useOn(
        ItemInstance* itemInstance, Player* player, Level* level, int x, int y, int z, int face, float clickX,
        float clickY, float clickZ
    ) override;
    bool isHandEquipped() const override;

protected:
    Tier tier;
};

#endif /* NET_MINECRAFT_WORLD_ITEM__HoeItem_H__ */