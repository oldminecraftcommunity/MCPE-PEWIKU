#pragma once
#include "CraftingPlace.h"
#include "InventoryTabColumn.h"
#include "../../Screen.h"
#include "../../components/buttons/IconButton.h"
#include "NameTag.h"
#include <memory>

class InventoryPage;
class ItemInstance;

// A panel with tabs on its side, above the hotbar. A workbench opens it on the crafting tab.
class InventoryScreen : public Screen
{
    using super = Screen;

public:
    InventoryScreen();
    explicit InventoryScreen(CraftingPlace place);
    ~InventoryScreen() override;

    void init() override;
    void setupPositions() override;
    void tick() override;
    void render(int xm, int ym, float a) override;
    bool closeOnPlayerHurt() override { return true; }
    bool hasHotbar() override { return true; }

protected:
    void mouseClicked(const MouseAction& event) override;
    void mouseReleased(const MouseAction& event) override;
    void mouseScrolled(int x, int y, int scrollDelta) override;
    void keyPressed(int key) override;

private:
    InventoryScreen(CraftingPlace place, bool startsWithCrafting);

    void addTab(const ItemInstance& icon, InventoryPage* page);
    void addSurvivalTabs();
    void addCreativeTabs();
    void choose(int tab);
    InventoryPage& page() const { return *pages[chosenTab]; }

    const CraftingPlace craftingPlace;
    const bool startsWithCrafting;
    InventoryTabColumn tabs;
    std::vector<std::unique_ptr<InventoryPage>> pages; // of the tabs
    int chosenTab;
    IntRectangle panel;
    IconButton closeButton;
    NameTag nameTag;
};
