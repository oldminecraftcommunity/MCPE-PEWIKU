#ifndef NET_MINECRAFT_WORLD_ITEM__TileItem_H__
#define NET_MINECRAFT_WORLD_ITEM__TileItem_H__

//package net.minecraft.world.item;

#include <string>
#include <vector>

#include "Item.h"
#include "ItemInstance.h"
#include "../entity/player/Player.h"
#include "../level/Level.h"
#include "../level/tile/Tile.h"

#include "../../network/RakNetInstance.h"
#include "../../network/packet/PlaceBlockPacket.h"

class TileItem : public Item
{
    using super = Item;

    int tileId;
    std::vector<std::string> variantNames;

public:
    TileItem(int id_) : super(id_) {
        this->tileId = id_ + 256;
        this->setIcon(Tile::tiles[id_ + 256]->getTexture(2));
    }

    int getTileId() { return tileId; }

    /// Names the kinds of the tile, in the order of their aux values
    TileItem* setVariantNames(const std::vector<std::string>& names) {
        variantNames = names;
        return this;
    }

    bool useOn(
        ItemInstance* instance, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY,
        float clickZ
    ) override {
        if (level->adventureSettings.immutableWorld) {
            const Tile* tile = Tile::tiles[tileId];
            if (tileId != ((Tile*)Tile::leaves)->id && tile->material != Material::plant) {
                return false;
            }
        }

        if (level->getTile(x, y, z) == Tile::topSnow->id) {
            face = 0;
        } else {
            switch (face) {
            case Facing::DOWN: y--; break;
            case Facing::UP: y++; break;
            case Facing::NORTH: z--; break;
            case Facing::SOUTH: z++; break;
            case Facing::WEST: x--; break;
            case Facing::EAST: x++; break;
            }
        }

        if (instance->count == 0) return false;

        if (level->mayPlace(tileId, x, y, z, false, static_cast<unsigned char>(face))) {
            Tile* tile = Tile::tiles[tileId];
            int data = tile->getPlacedOnFaceDataValue(
                level, x, y, z, face, clickX, clickY, clickZ, getLevelDataForAuxValue(instance->getAuxValue())
            );
            if (level->setTileAndData(x, y, z, tileId, data)) {
                Tile::tiles[tileId]->setPlacedBy(level, x, y, z, player);
                level->playSound(
                    x + 0.5f, y + 0.5f, z + 0.5f, tile->soundType->getStepSound(),
                    (tile->soundType->getVolume() + 1) / 2, tile->soundType->getPitch() * 0.8f
                );

                /*
                PlaceBlockPacket packet(player->entityId, x, y, z, face, tileId, instance->getAuxValue());
                //LOGI("Place block at @ {}, {}, {}\n", x, y, z);
                level->raknetInstance->send(packet);
*/
                instance->count--;
            }
            return true;
        }
        return false;
    }

    std::string getDescriptionId(const ItemInstance* instance) const override {
        if (variantNames.empty()) return getDescriptionId();
        const size_t variant = instance->getAuxValue();
        return getDescriptionId() + "." + variantNames[variant < variantNames.size() ? variant : 0];
    }

    std::string getDescriptionId() const override { return Tile::tiles[tileId]->getDescriptionId(); }
};

#endif /*NET_MINECRAFT_WORLD_ITEM__TileItem_H__*/
