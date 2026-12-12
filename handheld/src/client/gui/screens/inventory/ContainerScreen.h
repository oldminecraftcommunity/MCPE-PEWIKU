#pragma once
#include "../../Screen.h"
#include "../../components/ImageButton.h"
#include "../../components/InventoryPane.h"
#include "../../components/NameTag.h"
#include <memory>

class BaseContainerMenu;
class NinePatchLayer;

// Moves items between the player and a container. A click moves one item, a held press moves more the longer
// it lasts, and the right mouse button moves the whole stack.
class ContainerScreen : public Screen, protected Touch::IInventoryPaneCallback {
	typedef Screen super;
public:
	explicit ContainerScreen(BaseContainerMenu* menu);
	~ContainerScreen();

	void init() override;
	void setupPositions() override;
	void tick() override;
	void render(int xm, int ym, float a) override;
	bool renderGameBehind() override { return false; }
	bool closeOnPlayerHurt() override { return true; }
protected:
	void keyPressed(int key) override;
	void buttonClicked(Button* button) override;
	void mouseClicked(int x, int y, int buttonNum) override;
	void mouseScrolled(int x, int y, int scrollDelta) override;

	virtual std::vector<Touch::InventoryPane*> getPanes() = 0;
	// Moves up to this many items from a cell to the other side
	virtual bool moveItem(const Touch::InventoryPane* pane, int index, int count) = 0;
	virtual void renderContent() {}
	virtual const ItemInstance* getHoveredItem();

	static const int HeaderHeight = 26;

	BaseContainerMenu* menu;
private:
	bool addItem(const Touch::InventoryPane* pane, int index) override;
	void renderPane(Touch::InventoryPane& pane, int xm, int ym, float a);

	ImageButton closeButton;
	std::unique_ptr<NinePatchLayer> background, paneFrame;
	NameTag nameTag;
	float heldShare; // of the stack under the held pointer, from 0 to 1
};
