#include "CraftingPage.h"
#include "RecipePane.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"
#include "../../../renderer/Tesselator.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../../locale/I18n.h"
#include "../../../../util/Mth.h"
#include "../../../../world/entity/player/Inventory.h"
#include "../../../../world/item/ItemCategory.h"
#include "../../../../world/item/crafting/Recipes.h"
#include <algorithm>

static const int CategoryGap = 2;
static const int LineHeight = 10;
static const int IngredientHeight = 20;
static const int IngredientColumns = 2, IngredientRows = 2;
static const int CraftButtonHeight = 24;

CraftingPage::CraftingPage(Minecraft* minecraft, CraftingPlace place)
:	InventoryPage(minecraft),
	chosenCategory(0),
	chosenItem(nullptr)
{
	for (Recipe* recipe : Recipes::getInstance()->getRecipes())
		if (hasRecipe(place, *recipe)) items.emplace_back(new CraftableItem(recipe));
	createCategories();
	buttons.push_back(&craftButton);
	chosenItem = categories[chosenCategory].items.front();
	countOwned();
}

CraftingPage::~CraftingPage() = default;

void CraftingPage::createCategories()
{
	static const struct { int category; IntRectangle icon; } All[] = {
		{ ItemCategory::Structures,  IntRectangle( 0, 64, 32, 32) },
		{ ItemCategory::Tools,       IntRectangle( 0, 96, 32, 32) },
		{ ItemCategory::FoodArmor,   IntRectangle(32, 64, 32, 32) },
		{ ItemCategory::Decorations, IntRectangle(32, 96, 32, 32) },
	};
	for (const auto& definition : All) {
		Category category;
		for (const auto& item : items)
			if (item->result.getItem()->category & definition.category) category.items.push_back(item.get());
		if (category.items.empty()) continue;

		category.button.reset(new CraftingCategoryButton(minecraft, definition.icon));
		buttons.push_back(category.button.get());
		categories.push_back(std::move(category));
	}
}

void CraftingPage::setupPositions(const IntRectangle& area)
{
	// One category needs no choice
	const bool hasChoice = categories.size() > 1;
	int listX = area.x;
	for (size_t i = 0; i < categories.size(); ++i) {
		CraftingCategoryButton& button = *categories[i].button;
		button.x = area.x;
		button.y = area.y + (int)i * (button.height + CategoryGap);
		button.active = button.visible = hasChoice;
		if (hasChoice) listX = button.x + button.width;
	}

	const int detailsWidth = Mth::clamp(area.w * 36 / 100, 88, 140);
	details = IntRectangle(area.x + area.w - detailsWidth, area.y, detailsWidth, area.h);
	listWell = IntRectangle(listX, area.y, details.x - Gap - listX, area.h);

	craftButton.width = details.w;
	craftButton.height = CraftButtonHeight;
	craftButton.x = details.x;
	craftButton.y = details.y + details.h - CraftButtonHeight;
	choose(chosenCategory);
}

void CraftingPage::tick()
{
	pane->tick();
	countOwned();
}

void CraftingPage::scrollBy(float distance)
{
	pane->scrollBy(0, distance);
}

void CraftingPage::buttonClicked(Button* button)
{
	if (button == &craftButton) {
		chosenItem->craft(*minecraft->player);
		countOwned();
	}
	for (size_t i = 0; i < categories.size(); ++i)
		if (categories[i].button.get() == button) choose((int)i);
}

void CraftingPage::choose(int index)
{
	categories[chosenCategory].button->chosen = false;
	chosenCategory = index;
	Category& category = categories[index];
	category.button->chosen = true;

	// What can be crafted comes first. The rows do not move while the list is open.
	std::stable_sort(category.items.begin(), category.items.end(), [](const CraftableItem* a, const CraftableItem* b) {
		return a->canCraft() != b->canCraft() ? a->canCraft() : a->order < b->order;
	});
	pane.reset(new RecipePane(minecraft, getInside(listWell), category.items, [this](CraftableItem* item) { choose(item); }));
	pane->choose(0);
}

void CraftingPage::choose(CraftableItem* item)
{
	Font* font = minecraft->font;
	chosenItem = item;
	craftButton.setResult(item->result);
	craftButton.active = item->canCraft();

	nameLines = font->wrapWords(item->name, (float)details.w);
	ingredientsWell = IntRectangle(details.x, details.y + (int)nameLines.size() * LineHeight + 1,
		details.w, IngredientRows * IngredientHeight + 6);
	const int descriptionHeight = craftButton.y - ingredientsWell.y - ingredientsWell.h - Gap;
	descriptionLines = font->wrapWords(I18n::getDescriptionString(item->result), (float)details.w);
	if ((int)descriptionLines.size() > descriptionHeight / LineHeight)
		descriptionLines.resize(Mth::Max(0, descriptionHeight / LineHeight));
}

void CraftingPage::countOwned()
{
	ItemPack owned;
	Inventory* inventory = minecraft->player->inventory;
	for (int slot = Inventory::MAX_SELECTION_SIZE; slot < inventory->getContainerSize(); ++slot)
		if (const ItemInstance* item = inventory->getItem(slot))
			owned.add(ItemPack::getIdForItemInstance(item), item->count);
	for (const auto& item : items) item->countOwned(owned);
	craftButton.active = chosenItem->canCraft();
}

void CraftingPage::render(int xm, int ym, float a)
{
	renderWell(listWell);
	pane->render(xm, ym, a);

	for (size_t i = 0; i < nameLines.size(); ++i)
		drawString(minecraft->font, nameLines[i], details.x, details.y + (int)i * LineHeight, 0xffffffff);
	renderIngredients(xm, ym);
	renderDescription();
	for (Button* button : buttons) button->render(minecraft, xm, ym);
}

IntRectangle CraftingPage::getIngredientRect(int index) const
{
	const int width = ingredientsWell.w / IngredientColumns;
	return IntRectangle(ingredientsWell.x + index % IngredientColumns * width,
		ingredientsWell.y + 3 + index / IngredientColumns * IngredientHeight, width, IngredientHeight);
}

void CraftingPage::renderIngredients(int xm, int ym)
{
	static const float CountScale = 2.0f / 3;
	renderWell(ingredientsWell);

	hoveredIngredient = HoveredItem();
	for (size_t i = 0; i < chosenItem->ingredients.size(); ++i) {
		const CraftableItem::Ingredient& ingredient = chosenItem->ingredients[i];
		const IntRectangle rect = getIngredientRect((int)i);
		ItemInstance icon = ingredient.item;
		if (icon.getAuxValue() == Recipe::ANY_AUX_VALUE) icon.setAuxValue(0);
		ItemRenderer::renderGuiItem(minecraft->textures, &icon, rect.x + 3.0f, rect.y + 2.0f, 16, 1);

		char count[16];
		const int length = Gui::itemCountItoa(count, ingredient.owned);
		count[length] = '/';
		Gui::itemCountItoa(count + length + 1, ingredient.item.count);

		Tesselator& t = Tesselator::instance;
		t.scale2d(CountScale, CountScale);
		minecraft->font->drawShadow(count, (rect.x + 21) / CountScale, (rect.y + 8) / CountScale,
			ingredient.isEnough() ? 0xfff0f0f0 : 0xffff9080);
		t.resetScale();

		if (xm >= rect.x && xm < rect.x + rect.w && ym >= rect.y && ym < rect.y + rect.h)
			hoveredIngredient = HoveredItem(&ingredient.item);
	}
}

void CraftingPage::renderDescription()
{
	const int top = ingredientsWell.y + ingredientsWell.h + Gap;
	for (size_t i = 0; i < descriptionLines.size(); ++i)
		drawString(minecraft->font, descriptionLines[i], details.x, top + (int)i * LineHeight, 0xffe0e0e0);
}

HoveredItem CraftingPage::getHoveredItem()
{
	return hoveredIngredient;
}
