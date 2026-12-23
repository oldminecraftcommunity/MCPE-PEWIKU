#pragma once
#include "CraftingPlace.h"
#include "../../Screen.h"
#include "../../components/buttons/IconButton.h"
#include "NameTag.h"
#include <memory>

class InventoryPage;
class InventoryTab;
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

    struct Tab {
        std::unique_ptr<InventoryTab> button;
        std::unique_ptr<InventoryPage> page;
    };

    void addTab(const ItemInstance& icon, InventoryPage* page);
    void addSurvivalTabs();
    void addCreativeTabs();
    void choose(int tab);
    InventoryPage& page() const { return *tabs[chosenTab].page; }

    const CraftingPlace craftingPlace;
    const bool startsWithCrafting;
    std::vector<Tab> tabs; // from the bottom up
    int chosenTab;
    IntRectangle panel;
    IconButton closeButton;
    NameTag nameTag;
};
