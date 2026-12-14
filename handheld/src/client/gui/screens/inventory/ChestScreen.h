#pragma once
#include "ContainerScreen.h"
#include "../../components/HeaderBar.h"
#include "../../../../world/item/ItemInstance.h"

class ChestTileEntity;
class Player;

// The inventory on the left, the chest on the right
class ChestScreen : public ContainerScreen {
	typedef ContainerScreen super;
public:
	ChestScreen(Player* player, ChestTileEntity* chest);

	void init() override;
	void setupPositions() override;
private:
	struct FlyingItem {
		ItemInstance item;
		double startTime;
		float fromX, fromY, toX, toY;
	};

	std::vector<InventoryPane*> getPanes() override;
	bool moveItem(const InventoryPane* pane, int index, int count) override;
	bool isAllowed(int index) override { return true; }
	std::vector<const ItemInstance*> getItems(const InventoryPane* pane) override;
	void renderContent() override;

	void sendChestSlot(int slot);
	void addFlyingItem(const ItemInstance& item, InventoryPane& from, int fromIndex, InventoryPane& to, int toIndex);

	Player* player;
	ChestTileEntity* chest;
	HeaderBar playerHeader, chestHeader;
	std::unique_ptr<InventoryPane> playerPane, chestPane;
	std::vector<FlyingItem> flyingItems;
};
