#ifndef NET_MINECRAFT_CLIENT_PLAYER__KeyboardInput_H__
#define NET_MINECRAFT_CLIENT_PLAYER__KeyboardInput_H__

//package net.minecraft.client.player;

#include "IMoveInput.h"

class Options;
class Player;

class KeyboardInput : public IMoveInput
{
    static constexpr int NumKeys = 10;

public:
    static constexpr int KEY_UP = 0;
    static constexpr int KEY_DOWN = 1;
    static constexpr int KEY_LEFT = 2;
    static constexpr int KEY_RIGHT = 3;
    static constexpr int KEY_JUMP = 4;
    static constexpr int KEY_SNEAK = 5;
    static constexpr int KEY_CRAFT = 6;

    KeyboardInput(Options* options);

    void tick(Player* player) override;

    void setKey(int key, bool state) override;
    void releaseAllKeys() override;

protected:
    bool keys[NumKeys];
    Options* options;
};

#endif /*NET_MINECRAFT_CLIENT_PLAYER__KeyboardInput_H__*/
