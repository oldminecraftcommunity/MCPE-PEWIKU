#ifndef NET_MINECRAFT_WORLD_ITEM__LeafTileItem_H__
#define NET_MINECRAFT_WORLD_ITEM__LeafTileItem_H__

//package net.minecraft.world.item;

#include "TileItem.h"
#include "../level/tile/LeafTile.h"

class LeafTileItem: public TileItem
{
    using super = TileItem;
public:
    LeafTileItem(int id)
    :   super(id)
    {
        setMaxDamage(0);
        setStackedByData(true);
    }

    int getLevelDataForAuxValue(int auxValue) override {
        return auxValue | LeafTile::PERSISTENT_LEAF_BIT;
    }

    int getIcon(int itemAuxValue) override {
        return Tile::leaves->getTexture(0, itemAuxValue);
    }
};

#endif /*NET_MINECRAFT_WORLD_ITEM__LeafTileItem_H__*/
