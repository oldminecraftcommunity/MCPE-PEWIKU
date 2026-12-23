#ifndef NET_MINECRAFT_CLIENT__MouseHandler_H__
#define NET_MINECRAFT_CLIENT__MouseHandler_H__

//package net.minecraft.client;

class ITurnInput;

class MouseHandler
{
public:
    MouseHandler(ITurnInput* turnInput);
    MouseHandler();
    ~MouseHandler();

    void setTurnInput(ITurnInput* turnInput);

    // Locks the cursor to the window and hides it. A release without a grab leaves the cursor alone.
    void grab();
    void release();

    void poll();

    float xd = 0, yd = 0;

private:
    ITurnInput* _turnInput;
    bool _grabbed = false;
};

#endif /*NET_MINECRAFT_CLIENT__MouseHandler_H__*/
