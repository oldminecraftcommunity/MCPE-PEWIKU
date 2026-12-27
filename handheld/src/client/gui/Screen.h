#pragma once

#include "GuiComponent.h"
#include <memory>
#include <optional>
#include <vector>

class Font;
class GuiControl;
class GuiElement;
class Minecraft;
class MouseAction;
class ScrollList;
class TextBox;

class Screen : public GuiComponent
{
public:
    Screen();

    // Draws the list, then the buttons
    virtual void render(int xm, int ym, float a);

    void init(Minecraft* minecraft, int width, int height);
    virtual void init() {}

    void setSize(int width, int height);
    virtual void setupPositions() {}

    virtual void updateEvents();
    virtual bool handleBackEvent(bool isDown) { return false; }

    // The focused text box gets the keyboard
    void focusTextBox(TextBox* box);
    // Ends the text input; false when there was none
    bool blurTextBox();
    void renderTextInput(int xm, int ym);

    virtual void tick();
    virtual void removed() {}

    virtual bool renderGameBehind() { return true; }

    virtual bool isInGameScreen() { return true; }
    virtual bool closeOnPlayerHurt() { return false; }

    // What the player still has of the game's interface
    virtual bool hasHotbar() { return false; }
    virtual bool showsMessages() { return false; }

    virtual void lostFocus();

    int width, height;
    bool passEvents;

protected:
    virtual void mouseClicked(const MouseAction& event);
    virtual void mouseReleased(const MouseAction& event);
    virtual void mouseScrolled(int x, int y, int scrollDelta);
    virtual void keyPressed(int eventKey);
    virtual void keyboardNewChar(char inputChar) {}

    // A shade over the game
    void renderBackground();
    // The turning panorama
    void renderMenuBackground();

    // Highlights the control that the arrow keys start from
    void selectFirstControl();
    bool isReachedByKeys() const { return !selected.expired() && !isSelectedByPointer; }
    bool hasPress() const { return !pressed.expired(); }
    // The box in the page that the keyboard of a phone types into. The keyboard covers the lower half of the screen,
    // the positions are set again when it comes and goes.
    const TextBox* getBoxOverKeyboard() const;

    Minecraft* minecraft;
    Font* font;

    // What answers to the pointer: the last of the buttons is on top, the list is under them
    std::vector<GuiElement*> buttons;
    ScrollList* list;

    std::vector<GuiControl*> tabOrder; // the arrow keys walk over these controls
    int tabIndex;

private:
    struct Press {
        int x;
        float y;
        double timeMs;
    };

    void mouseEvent();
    void keyboardEvent();
    void keyboardTextEvent();

    GuiControl* controlAt(int x, float y);
    void pressControl();
    // The finger has moved: sideways it drags the slider, up or down the list
    void chooseDrag(float x, float y);
    // Ends the press; null when there was none
    GuiControl* releaseControl();
    void select(GuiControl* control);
    void hover(GuiControl* control);
    void walk(int step);

    // A click can delete controls, so the screen does not hold plain pointers
    std::weak_ptr<GuiControl> pressed, selected;
    std::optional<Press> undecided; // of a finger on a slider in the list
    bool isSelectedByPointer;
    TextBox* focusedTextBox;
    int pointerX, pointerY; // in window pixels
};
