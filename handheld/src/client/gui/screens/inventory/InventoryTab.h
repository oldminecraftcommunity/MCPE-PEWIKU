#pragma once
#include "../../components/buttons/Button.h"
#include "../../../../world/item/ItemInstance.h"
#include <memory>

class NinePatchLayer;

// A tab on the side of the inventory panel, with an item as its icon. The chosen one is a part of the panel.
class InventoryTab : public Button {
public:
	InventoryTab(Minecraft* minecraft, const ItemInstance& icon, bool isOnTheRight);
	~InventoryTab();

	bool chosen = false;
protected:
	void renderBg(Minecraft* minecraft, int xm, int ym) override;
	void renderFace(Minecraft* minecraft, int xm, int ym) override;
private:
	const ItemInstance icon;
	std::unique_ptr<NinePatchLayer> background;
};
