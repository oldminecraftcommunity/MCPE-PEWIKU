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
class QuestionWindow;
class ScrollList;
class TextBox;

class Screen : public GuiComponent
{
public:
    Screen();
    ~Screen() override;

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
    // Over the page: the question and the page of a text box
    void renderOver(int xm, int ym);

    // Stands over the page until closeQuestion() and gets all the presses and keys. Its field, if there is one, gets
    // the keyboard on a computer at once
    QuestionWindow& ask(std::unique_ptr<QuestionWindow> window);
    void closeQuestion();
    bool isAsking() const { return question != nullptr; }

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

    // "Back" of a phone: the keyboard goes away, then the first answer of the question is given
    bool leaveInput();

    // Highlights the control that the arrow keys start from
    void selectFirstControl();
    // Else the first key shows where the selection is
    virtual bool isSelectedAtOnce() const { return true; }
    bool isReachedByKeys() const { return !selected.expired() && !isSelectedByPointer; }
    bool hasPress() const { return !pressed.expired(); }
    // The box in the page that the keyboard of a phone types into. The keyboard covers the lower half of the screen,
    // the positions are set again when it comes and goes.
    const TextBox* getBoxOverKeyboard() const;

    Minecraft* minecraft;
    Font* font;

    // What answers to the pointer: the last of the buttons is on top, the lists are under them
    std::vector<GuiElement*> buttons;
    ScrollList* list;
    ScrollList* sideList; // of the categories
    // The wheel moves the side list only while the pointer is over it, and the main one from everywhere else
    bool isSideListWheeled(int x, int y) const;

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

    // The positions of the page and of the question
    void place();
    bool isTypingInQuestion() const;
    bool hasScreenKeyboard() const;
    GuiControl* controlAt(int x, float y);
    // Null for a point outside the lists
    ScrollList* listAt(int x, float y) const;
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
    // The closed one can be in the middle of a click, so it stays until the next tick
    std::unique_ptr<QuestionWindow> question, closedQuestion;
};
