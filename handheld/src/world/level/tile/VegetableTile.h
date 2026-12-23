#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__VegetableTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__VegetableTile_H__

#include "CropTile.h"

// Carrots and potatoes, from 0.8: planted from the vegetable itself, drawn in four stages
class VegetableTile : public CropTile
{
    using super = CropTile;

public:
    // The item is read when needed, since tiles are made before items
    VegetableTile(int id, int tex, Item** vegetable);

protected:
    Item* getBaseSeed() override;
    Item* getBasePlant() override;
    int getStageTexture(int data) override;

private:
    Item** vegetable;
};

#endif /* NET_MINECRAFT_WORLD_LEVEL_TILE__VegetableTile_H__ */
