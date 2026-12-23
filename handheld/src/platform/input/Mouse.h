#ifndef MOUSE_H__
#define MOUSE_H__

#include <vector>
#include "../log.h"

/** A mouse action such as a button press, release or mouse movement */
class MouseAction
{
public:
    static constexpr char ACTION_MOVE = 0;
    static constexpr char ACTION_LEFT = 1;
    static constexpr char ACTION_RIGHT = 2;
    static constexpr char ACTION_WHEEL = 3;

    static constexpr char DATA_UP = 0;
    static constexpr char DATA_DOWN = 1;

    MouseAction(char actionButtonId, char buttonData, short x, short y, char pointerId);
    MouseAction(char actionButtonId, char buttonData, short x, short y, short dx, short dy, char pointerId);

    bool isButton() const;

    short x, y;
    short dx, dy;
    char action;
    char data;
    char pointerId;
};

/* Iterators */
using MouseActionVec = std::vector<MouseAction>;
using MouseActionIt = MouseActionVec::iterator;
using MouseActionCIt = MouseActionVec::const_iterator;

class MouseDevice
{
public:
    static constexpr int MAX_NUM_BUTTONS = 4;

    MouseDevice();

    char getButtonState(int buttonId);
    bool isButtonDown(int buttonId);

    /// Was the current movement the first movement after mouse down?
    bool wasFirstMovement();

    short getX();
    short getY();

    short getDX();
    short getDY();

    void reset();
    void reset2();

    bool next();
    void rewind();

    bool getEventButtonState();
    char getEventButton();
    const MouseAction& getEvent();

    void feed(char actionButtonId, char buttonData, short x, short y);
    void feed(char actionButtonId, char buttonData, short x, short y, short dx, short dy);

private:
    int _index = -1;
    short _x = 0, _y = 0;
    short _dx = DELTA_NOTSET, _dy = DELTA_NOTSET;
    short _xOld = 0, _yOld = 0;
    char _buttonStates[MAX_NUM_BUTTONS];
    std::vector<MouseAction> _inputs;
    int _firstMovementType = 0;
    static constexpr int DELTA_NOTSET = -9999;
};

/** A static mouse class, written to resemble the one in lwjgl somewhat
    UPDATE: which is very silly, since it doesn't support multi touch... */
class Mouse
{
public:
    static char getButtonState(int buttonId);
    static bool isButtonDown(int buttonId);

    static short getX();
    static short getY();

    static short getDX();
    static short getDY();

    static void reset();
    static void reset2();

    static bool next();
    static void rewind();

    static bool getEventButtonState();
    static char getEventButton();
    static const MouseAction& getEvent();

    static void feed(char actionButtonId, char buttonData, short x, short y);
    static void feed(char actionButtonId, char buttonData, short x, short y, short dx, short dy);

private:
    static MouseDevice _instance;
};

#endif //MOUSE_H__
