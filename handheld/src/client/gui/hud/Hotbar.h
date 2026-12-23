#pragma once

#include "../GuiComponent.h"
#include "HotbarLayout.h"
#include "../../player/input/touchscreen/TouchAreaModel.h"

class Config;
class Minecraft;
class MouseAction;

// The items at hand at the bottom of the screen. With a touchscreen the last slot opens the inventory.
class Hotbar : public GuiComponent
{
public:
    static constexpr int Height = HotbarLayout::Height;

    explicit Hotbar(Minecraft* minecraft);

    void onConfigChanged(const Config& config);
    void tick();
    void render(float a, float alpha);
    // For a moment after the choice
    void renderItemName();

    // At a point of the window; -1 outside the slots
    int getSlotAt(int x, int y) const;
    bool isInside(int x, int y) const { return getSlotAt(x, y) >= 0; }
    int getItemSlots() const;
    bool isItemSlot(int slot) const { return slot >= 0 && slot < getItemSlots(); }
    // A press here does not turn the camera. The area reaches the left (-1) or the right (1) edge of the window.
    RectangleArea getTouchArea(int edge) const;

    void click(int x, int y);
    void cancelHold() { heldSlot = -1; }
    void trackHold(const MouseAction& event);
    void flash(int slot);
    void showItemName() { nameSeconds = 0; }
    // Throws the items of a slot. Creative has no items of its own: there the slot only becomes empty.
    void drop(int slot);

private:
    IntRectangle getBounds() const;
    bool isHeldToDrop() const;

    void renderSlots(float alpha);
    void renderDropProgress(float a);
    void renderChosenFrame();
    void renderFlash();
    void renderItems();

    Minecraft* const minecraft;
    int slots;

    int flashedSlot = -1;
    double flashStart = 0;
    float nameSeconds;

    int heldSlot = -1; // is emptied when it is held long enough
    int heldTicks = 0;
};
