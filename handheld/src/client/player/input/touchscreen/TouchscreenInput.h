#ifndef NET_MINECRAFT_CLIENT_PLAYER_INPUT_TOUCHSCREEN_TouchscreenInput_H__
#define NET_MINECRAFT_CLIENT_PLAYER_INPUT_TOUCHSCREEN_TouchscreenInput_H__

//package net.minecraft.client.player;

#include "../IMoveInput.h"
#include "../../../gui/GuiComponent.h"
#include "TouchAreaModel.h"
#include "../../../renderer/RenderChunk.h"

class Options;
class Player;
class Minecraft;
class PolygonArea;

class TouchscreenInput_TestFps : public IMoveInput, public GuiComponent
{
public:
    static constexpr int KEY_UP = 0;
    static constexpr int KEY_DOWN = 1;
    static constexpr int KEY_LEFT = 2;
    static constexpr int KEY_RIGHT = 3;
    static constexpr int KEY_JUMP = 4;
    static constexpr int KEY_SNEAK = 5;
    static constexpr int KEY_CRAFT = 6;
    static constexpr int NumKeys = 7;

    TouchscreenInput_TestFps(Minecraft* mc, Options* options);
    ~TouchscreenInput_TestFps() override;

    void onConfigChanged(const Config& c) override;

    void tick(Player* player) override;
    void render(float a) override;

    void setKey(int key, bool state) override;
    void releaseAllKeys() override;

    const RectangleArea& getRectangleArea();
    const RectangleArea& getChatRectangleArea();

private:
    void clear();
    void openChat();

    RectangleArea _boundingRectangle;

    bool _keys[NumKeys];
    Options* _options;

    bool _pressedJump = false;
    bool _forward = false;
    bool _northJump = false;
    bool _renderFlightImage = false;
    TouchAreaModel _model;
    Minecraft* _minecraft;

    RectangleArea* aLeft = nullptr;
    RectangleArea* aRight = nullptr;
    RectangleArea* aUp = nullptr;
    RectangleArea* aDown = nullptr;
    RectangleArea* aChat = nullptr;
    //RectangleArea* aUpJump;
    RectangleArea* aJump = nullptr;
    RectangleArea* aUpLeft = nullptr;
    RectangleArea* aUpRight = nullptr;
    int _chatPointer = -1; // the pointer that pressed the chat button, or -1

    RenderChunk _render;
    bool _allowHeightChange = false;
    float _sneakTapTime = -999;

    bool _buttons[8];
    bool isButtonDown(int areaId);
    void rebuild();
};

#endif /*NET_MINECRAFT_CLIENT_PLAYER_INPUT_TOUCHSCREEN_TouchscreenInput_H__*/
