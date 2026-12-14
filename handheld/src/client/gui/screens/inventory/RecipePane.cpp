#include "RecipePane.h"
#include "CraftableItem.h"
#include "../../Gui.h"
#include "../../../Minecraft.h"
#include "../../style/ControlState.h"
#include "../../style/Frames.h"
#include "../../style/SmallText.h"
#include "../../../renderer/entity/ItemRenderer.h"

static const int RowHeight = 22;
static const int TextColor = 0xfff0f0f0, MissingTextColor = 0xff928a87;

RecipePane::RecipePane(Minecraft* minecraft, const IntRectangle& rect, const Items& items, std::function<void(CraftableItem*)> onChoose)
:	super(SF_LockX | SF_ShowScrollbar, rect, IntRectangle(0, 0, rect.w, RowHeight), 1, (int)items.size()),
	rect(rect),
	minecraft(minecraft),
	items(items),
	onChoose(std::move(onChoose))
{
}

void RecipePane::choose(int index)
{
	setSelected(index, true);
	onChoose(items[index]);
}

bool RecipePane::onSelect(int index, bool selected)
{
	if (selected) onChoose(items[index]);
	return selected;
}

void RecipePane::renderBatch(std::vector<GridItem>& visibleRows, float alpha)
{
	fill(rect.x, rect.y, rect.x + rect.w, rect.y + rect.h, BackgroundColor);
	glEnable2(GL_SCISSOR_TEST);
	minecraft->gui.setScissorRect(rect);
	for (const GridItem& row : visibleRows) renderRow(row, *items[row.id]);
	glDisable2(GL_SCISSOR_TEST);
	renderEdgeShade(rect, false);
	renderScrollBar(rect);
}

// What can be crafted stands out of the list, the rest lies on its bottom
void RecipePane::renderRow(const GridItem& row, const CraftableItem& item)
{
	Font* font = minecraft->font;
	const float x = Gui::scale.align(row.xf);
	const float y = Gui::scale.align(row.yf);
	const float width = (float)rect.w, height = (float)RowHeight;
	const bool canCraft = item.canCraft(), isHovered = row.id == getHoveredIndex();

	if (canCraft)
		drawShaded(row.selected ? 1.0f : 0.8f, isHovered, [&] { Frames::draw(minecraft, Frames::Raised, x, y, width, height); });
	else if (isHovered || row.selected)
		fill(x, y, x + rect.w, y + RowHeight, 0xff454140);
	glEnable2(GL_BLEND);
	if (row.selected) Frames::draw(minecraft, Frames::Chosen, x, y, width, height);
	ItemRenderer::renderGuiItem(minecraft->textures, &item.result, x + 5, y + 3, 16, canCraft ? 1.0f : 0.5f);

	const int color = canCraft ? TextColor : MissingTextColor;
	font->drawShadow(item.name, x + 26, y + (RowHeight - 8) / 2, color);
	if (item.owned > 0) {
		const std::string owned = SmallText::formatCount(item.owned);
		SmallText::draw(*font, owned, x + rect.w - 4 - SmallText::getWidth(*font, owned), y + RowHeight - 8, color);
	}
}
