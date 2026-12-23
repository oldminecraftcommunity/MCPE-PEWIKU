#ifndef NET_MINECRAFT_CLIENT_GAMEMODE__CreativeMode_H__
#define NET_MINECRAFT_CLIENT_GAMEMODE__CreativeMode_H__

//package net.minecraft.client.gamemode;

#include "GameMode.h"

class CreativeMode : public GameMode
{
    using super = GameMode;

public:
    CreativeMode(Minecraft* minecraft);

    void startDestroyBlock(int x, int y, int z, int face) override;
    void continueDestroyBlock(int x, int y, int z, int face) override;
    void stopDestroyBlock() override;

    bool isCreativeType() override;

    void initAbilities(Abilities& abilities) override;

    void releaseUsingItem(Player* player) override;

private:
    void creativeDestroyBlock(int x, int y, int z, int face);
};

#endif /*NET_MINECRAFT_CLIENT_GAMEMODE__CreativeMode_H__*/
