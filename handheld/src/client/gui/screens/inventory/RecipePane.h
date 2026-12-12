#pragma once
#include "../../components/ScrollingPane.h"
#include <functional>
#include <memory>

class CraftableItem;
class Minecraft;
class NinePatchLayer;

// The scrolled list of things to craft
class RecipePane : public ScrollingPane {
	typedef ScrollingPane super;
public:
	typedef std::vector<CraftableItem*> Items;

	RecipePane(Minecraft* minecraft, const IntRectangle& rect, const Items& items, std::function<void(CraftableItem*)> onChoose);
	~RecipePane();

	void choose(int index);
	const IntRectangle rect;
private:
	void renderBatch(std::vector<GridItem>& visibleRows, float alpha) override;
	void renderRow(const GridItem& row, const CraftableItem& item);
	void renderOwned(int owned, float right, float y, int color);
	bool onSelect(int index, bool selected) override;

	Minecraft* minecraft;
	const Items items;
	const std::function<void(CraftableItem*)> onChoose;
	std::unique_ptr<NinePatchLayer> background, chosenFrame;
};
