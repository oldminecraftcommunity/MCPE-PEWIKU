#include "RecipePane.h"
#include "CraftableItem.h"
#include "../../Gui.h"
#include "../../components/ControlState.h"
#include "../../components/FrameSprites.h"
#include "../../components/NinePatch.h"
#include "../../../renderer/entity/ItemRenderer.h"

static const int RowHeight = 22;
static const int TextColor = 0xfff0f0f0, MissingTextColor = 0xff928a87;

RecipePane::RecipePane(Minecraft* minecraft, const IntRectangle& rect, const Items& items, std::function<void(CraftableItem*)> onChoose)
:	super(SF_LockX | SF_ShowScrollbar, rect, IntRectangle(0, 0, rect.w, RowHeight), 1, (int)items.size(), Gui::GuiScale),
	rect(rect),
	minecraft(minecraft),
	items(items),
	onChoose(std::move(onChoose))
{
	NinePatchFactory atlas(minecraft->textures, "gui/spritesheet.png");
	background.reset(atlas.createSymmetrical(FrameSprites::Raised, 2, 2, (float)rect.w, (float)RowHeight));
	chosenFrame.reset(atlas.createSymmetrical(IntRectangle(10, 42, 16, 16), 5, 5, (float)rect.w, (float)RowHeight));
}

RecipePane::~RecipePane() = default;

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
	Tesselator& t = Tesselator::instance;
	const float x = Gui::floorAlignToScreenPixel(row.xf);
	const float y = Gui::floorAlignToScreenPixel(row.yf);
	const bool canCraft = item.canCraft(), isHovered = row.id == getHoveredIndex();

	if (canCraft)
		drawShaded(row.selected ? 1.0f : 0.8f, isHovered, [&] { background->draw(t, x, y); });
	else if (isHovered || row.selected)
		fill(x, y, x + rect.w, y + RowHeight, 0xff454140);
	glEnable2(GL_BLEND);
	if (row.selected) chosenFrame->draw(t, x, y);
	ItemRenderer::renderGuiItem(minecraft->textures, &item.result, x + 5, y + 3, 16, canCraft ? 1.0f : 0.5f);

	const int color = canCraft ? TextColor : MissingTextColor;
	font->drawShadow(item.name, x + 26, y + (RowHeight - 8) / 2, color);
	if (item.owned > 0) renderOwned(item.owned, x + rect.w - 5, y + RowHeight - 9, color);
}

void RecipePane::renderOwned(int owned, float right, float y, int color)
{
	static const float Scale = 2 / 3.0f;
	char count[16];
	const int length = Gui::itemCountItoa(count, owned);
	Tesselator& t = Tesselator::instance;
	t.scale2d(Scale, Scale);
	minecraft->font->draw(count, Gui::floorAlignToScreenPixel(right / Scale - length * 6),
		Gui::floorAlignToScreenPixel(y / Scale), color);
	t.resetScale();
}
