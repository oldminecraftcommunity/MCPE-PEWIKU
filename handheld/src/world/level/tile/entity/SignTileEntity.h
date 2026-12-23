#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__SignTileEntity_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__SignTileEntity_H__

//package net.minecraft.world.level.tile.entity;

/* import net.minecraft.network.packet.* */

#include "../../../../nbt/Tag.h"

#include "TileEntity.h"

class SignTileEntity : public TileEntity
{
    using super = TileEntity;

public:
    static constexpr int MAX_LINE_LENGTH = 15;
    // Cuts a line to MAX_LINE_LENGTH characters
    static void limitLine(std::string& line);
    static constexpr int NUM_LINES = 4;

    SignTileEntity();

    /*@Override*/
    bool save(CompoundTag& tag) override;
    /*@Override*/
    void load(const CompoundTag& tag) override;
    bool shouldSave() override;

    bool isEditable();
    void setEditable(bool isEditable);
    void setLevelAndPos(Level* level, int x, int y, int z) override;

    Packet* getUpdatePacket() override;
    void onUpdatePacket(const CompoundTag& tag) override;

    std::string messages[NUM_LINES];

private:
    void loadMessages(const CompoundTag& tag);

    bool editable;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__SignTileEntity_H__*/
