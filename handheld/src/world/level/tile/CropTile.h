#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__CropTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__CropTile_H__

#include "Bush.h"

class Item;
class ItemInstance;

// Wheat: grows on farmland in eight stages, from seeds
class CropTile : public Bush
{
    using super = Bush;

public:
    CropTile(int id, int tex);
    bool mayPlaceOn(int tile) override;
    void tick(Level* level, int x, int y, int z, Random* random) override;

    int getTexture(LevelSource* level, int x, int y, int z, int face) override;
    int getTexture(int face, int data) override;

    int getRenderShape() override;

    void spawnResources(Level* level, int x, int y, int z, int data, float odds) override;
    int getResource(int data, Random* random) override;
    int getResourceCount(Random* random) override;

    void growCropsToMax(Level* level, int x, int y, int z);

    // Any crop on farmland: wheat, carrots, potatoes or beetroots
    static bool isCrop(int tile);

protected:
    // What it is planted from and what it gives when ripe
    virtual Item* getBaseSeed();
    virtual Item* getBasePlant();
    // The texture for a growth stage, from 0 to 7
    virtual int getStageTexture(int data);
    // An item that pops out of the tile, as a crop drops it
    void spawnItem(Level* level, int x, int y, int z, const ItemInstance& item);

    static constexpr int RipeData = 7;

private:
    float getGrowthSpeed(Level* level, int x, int y, int z);
};

#endif /* NET_MINECRAFT_WORLD_LEVEL_TILE__CropTile_H__ */
