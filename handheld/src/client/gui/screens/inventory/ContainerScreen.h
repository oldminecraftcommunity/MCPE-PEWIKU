#pragma once
#include "../../Screen.h"
#include "../../components/HeaderBar.h"
#include "../../components/buttons/IconButton.h"
#include "InventoryPane.h"
#include "NameTag.h"
#include <memory>

class BaseContainerMenu;

// Moves items between the player and a container. A click moves one item, a held press moves more the longer
// it lasts, and the right mouse button moves the whole stack.
class ContainerScreen : public Screen, protected IInventoryPaneCallback
{
    using super = Screen;

public:
    // Two titles name the halves of the screen
    ContainerScreen(BaseContainerMenu* menu, const std::string& titleId, const std::string& secondTitleId = "");
    ~ContainerScreen() override;

    void init() override;
    void setupPositions() override;
    void tick() override;
    void render(int xm, int ym, float a) override;
    bool renderGameBehind() override { return false; }
    bool closeOnPlayerHurt() override { return true; }

protected:
    void keyPressed(int key) override;
    void mouseClicked(const MouseAction& event) override;
    void mouseReleased(const MouseAction& event) override;
    void mouseScrolled(int x, int y, int scrollDelta) override;

    virtual std::vector<InventoryPane*> getPanes() = 0;
    // Moves up to this many items from a cell to the other side
    virtual bool moveItem(const InventoryPane* pane, int index, int count) = 0;
    virtual void renderContent() {}
    virtual const ItemInstance* getHoveredItem();

    HeaderBar header;
    IconButton closeButton;
    BaseContainerMenu* menu;

private:
    bool addItem(const InventoryPane* pane, int index) override;
    void onHold(InventoryPane& pane, int index) override;

    NameTag nameTag;
};
