#ifndef NET_MINECRAFT_CLIENT_PLAYER__RemotePlayer_H__
#define NET_MINECRAFT_CLIENT_PLAYER__RemotePlayer_H__

//package net.minecraft.client.player;

#include "../../world/entity/player/Player.h"

class Level;

class RemotePlayer : public Player
{
    using super = Player;

public:
    RemotePlayer(Level* level, bool isCreative);
    void aiStep() override;
    void tick() override;

private:
    bool hasStartedUsingItem;
};

#endif /*NET_MINECRAFT_CLIENT_PLAYER__RemotePlayer_H__*/
