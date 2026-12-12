#pragma once
#include "../../components/ButtonBackground.h"
#include "../../components/ImageButton.h"

// Opens a category of recipes. The chosen one sinks and has no border with the list to the right of it.
class CraftingCategoryButton : public ImageButton {
public:
	CraftingCategoryButton(Minecraft* minecraft, const IntRectangle& icon);

	static const int Size = 24;
	bool chosen = false;
protected:
	void renderBg(Minecraft* minecraft, int xm, int ym) override;
private:
	ButtonBackground skin;
};
