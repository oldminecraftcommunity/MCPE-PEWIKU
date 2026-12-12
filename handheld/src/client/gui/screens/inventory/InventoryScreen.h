#pragma once
#include "CraftingPlace.h"
#include "../../Screen.h"
#include "../../components/ImageWithBackground.h"
#include "../../components/NameTag.h"
#include <memory>

class InventoryPage;
class InventoryTab;
class ItemInstance;
class NinePatchLayer;

// A panel with tabs on its side, above the hotbar. A workbench opens it on the crafting tab.
class InventoryScreen : public Screen {
	typedef Screen super;
public:
	InventoryScreen();
	explicit InventoryScreen(CraftingPlace place);
	~InventoryScreen();

	void init() override;
	void setupPositions() override;
	void tick() override;
	void render(int xm, int ym, float a) override;
	void removed() override;
	bool closeOnPlayerHurt() override { return true; }
protected:
	void buttonClicked(Button* button) override;
	void mouseClicked(int x, int y, int buttonNum) override;
	void mouseScrolled(int x, int y, int scrollDelta) override;
	void keyPressed(int key) override;
private:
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
	std::unique_ptr<NinePatchLayer> panelBackground;
	ImageWithBackground closeButton;
	NameTag nameTag;
};
