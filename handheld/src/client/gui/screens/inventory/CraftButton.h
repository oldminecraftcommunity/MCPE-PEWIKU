#pragma once
#include "../../components/Button.h"
#include "../../../../world/item/ItemInstance.h"

// "Create" with the count and the icon of the result
class CraftButton : public Touch::TButton {
public:
	CraftButton();
	void setResult(const ItemInstance& item) { result = item; }
protected:
	void renderFace(Minecraft* minecraft, int xm, int ym) override;
private:
	ItemInstance result;
};
