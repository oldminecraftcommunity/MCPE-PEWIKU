#pragma once
#include "ContainerScreen.h"
#include "../../components/Button.h"
#include "../../../../world/item/ItemInstance.h"

class ChestTileEntity;
class Player;

// The inventory on the left, the chest on the right
class ChestScreen : public ContainerScreen {
	typedef ContainerScreen super;
public:
	ChestScreen(Player* player, ChestTileEntity* chest);
	~ChestScreen();

	void init() override;
	void setupPositions() override;
	void removed() override;
private:
	struct FlyingItem {
		ItemInstance item;
		double startTime;
		float fromX, fromY, toX, toY;
	};

	std::vector<Touch::InventoryPane*> getPanes() override;
	bool moveItem(const Touch::InventoryPane* pane, int index, int count) override;
	bool isAllowed(int index) override { return true; }
	std::vector<const ItemInstance*> getItems(const Touch::InventoryPane* pane) override;
	void renderContent() override;

	void sendChestSlot(int slot);
	void addFlyingItem(const ItemInstance& item, Touch::InventoryPane& from, int fromIndex, Touch::InventoryPane& to, int toIndex);

	Player* player;
	ChestTileEntity* chest;
	Touch::THeader playerHeader, chestHeader;
	std::unique_ptr<Touch::InventoryPane> playerPane, chestPane;
	std::vector<FlyingItem> flyingItems;
};
