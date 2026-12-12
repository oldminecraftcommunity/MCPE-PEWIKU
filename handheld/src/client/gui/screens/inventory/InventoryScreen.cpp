#include "InventoryScreen.h"
#include "ArmorPage.h"
#include "CraftingPage.h"
#include "InventoryTab.h"
#include "ItemsPage.h"
#include "../../components/NinePatch.h"
#include "../../../player/LocalPlayer.h"
#include "../../../../platform/input/Keyboard.h"
#include "../../../../platform/input/Mouse.h"
#include "../../../../world/entity/player/Inventory.h"
#include "../../../../world/item/CreativeItems.h"

static const int HotbarHeight = 22;
static const int ScreenMargin = 2;
static const int TabGap = 2;
static const int MaxTabSize = 30;
static const int MostTabs = 5; // with the close button
static const int PanelBorder = 3; // the chosen tab covers it
static const int PanelMargin = 6; // around the page, with the border
static const float ScrollStep = 26;

InventoryScreen::InventoryScreen()
:	craftingPlace(CraftingPlace::Hands),
	startsWithCrafting(false),
	chosenTab(0),
	closeButton(-1)
{
}

InventoryScreen::InventoryScreen(CraftingPlace place)
:	craftingPlace(place),
	startsWithCrafting(true),
	chosenTab(0),
	closeButton(-1)
{
}

InventoryScreen::~InventoryScreen() = default;

void InventoryScreen::init()
{
	closeButton.init(minecraft, "gui/spritesheet.png", IntRectangle(64, 4, 10, 11), 15, 16.5f);
	nameTag.init(minecraft);
	panelBackground.reset(NinePatchFactory(minecraft->textures, "gui/spritesheet.png")
		.createSymmetrical(IntRectangle(34, 43, 14, 14), PanelBorder, PanelBorder));

	if (minecraft->isCreativeMode()) addCreativeTabs();
	else addSurvivalTabs();
	choose(startsWithCrafting ? 1 : 0);
}

void InventoryScreen::addTab(const ItemInstance& icon, InventoryPage* page)
{
	Tab tab;
	tab.button.reset(new InventoryTab(minecraft, icon, minecraft->options.isLeftHanded));
	tab.page.reset(page);
	tabs.push_back(std::move(tab));
}

void InventoryScreen::addSurvivalTabs()
{
	std::vector<int> slots;
	for (int slot = Inventory::MAX_SELECTION_SIZE; slot < minecraft->player->inventory->getContainerSize(); ++slot)
		slots.push_back(slot);

	const Tile* craftingTile = craftingPlace == CraftingPlace::Stonecutter ? Tile::stonecutterBench : Tile::workBench;
	addTab(ItemInstance(Tile::chest), new ItemsPage(minecraft, slots));
	addTab(ItemInstance(craftingTile), new CraftingPage(minecraft, craftingPlace));
	addTab(ItemInstance(Item::chestplate_iron), new ArmorPage(minecraft));
}

void InventoryScreen::addCreativeTabs()
{
	const struct { CreativeTab items; ItemInstance icon; } all[] = {
		{ CreativeTab::Blocks,      ItemInstance(Tile::redBrick) },
		{ CreativeTab::Decorations, ItemInstance(Tile::bookshelf) },
		{ CreativeTab::Tools,       ItemInstance(Item::sword_iron) },
		{ CreativeTab::Items,       ItemInstance(Item::seeds_wheat) },
	};
	Inventory* inventory = minecraft->player->inventory;
	for (const auto& tab : all) {
		std::vector<int> slots;
		for (const ItemInstance& item : getCreativeItems(tab.items))
			slots.push_back(inventory->getSlot(item.id, item.getAuxValue()));
		addTab(tab.icon, new ItemsPage(minecraft, slots));
	}
}

void InventoryScreen::choose(int tab)
{
	chosenTab = tab;
	buttons.clear();
	buttons.push_back(&closeButton);
	for (int i = 0; i < (int)tabs.size(); ++i) {
		tabs[i].button->chosen = i == tab;
		buttons.push_back(tabs[i].button.get());
	}
	const std::vector<Button*>& pageButtons = page().getButtons();
	buttons.insert(buttons.end(), pageButtons.begin(), pageButtons.end());
}

void InventoryScreen::setupPositions()
{
	const bool tabsOnTheRight = minecraft->options.isLeftHanded;
	const int panelHeight = height - HotbarHeight - 1 - ScreenMargin;
	const int tabSize = Mth::Min(MaxTabSize, panelHeight / MostTabs - TabGap);

	const int tabsWidth = tabSize - PanelBorder;
	const int pageWidth = InventoryPage::fitGrid(width - 2 * ScreenMargin - tabsWidth - 2 * PanelMargin);
	const int panelWidth = pageWidth + 2 * PanelMargin;
	const int left = (width - tabsWidth - panelWidth) / 2;

	panel = IntRectangle(tabsOnTheRight ? left : left + tabsWidth, ScreenMargin, panelWidth, panelHeight);
	panelBackground->setSize((float)panel.w, (float)panel.h);
	const IntRectangle page(panel.x + PanelMargin, panel.y + PanelMargin, pageWidth, panel.h - 2 * PanelMargin);

	const int tabX = tabsOnTheRight ? panel.x + panel.w - PanelBorder : panel.x + PanelBorder - tabSize;
	closeButton.x = tabsOnTheRight ? panel.x + panel.w : tabX;
	closeButton.y = panel.y;
	closeButton.width = tabsWidth;
	closeButton.height = tabSize - 1;
	for (size_t i = 0; i < tabs.size(); ++i) {
		InventoryTab& button = *tabs[i].button;
		button.width = button.height = tabSize;
		button.x = tabX;
		button.y = panel.y + panel.h - tabSize - 1 - (int)i * (tabSize + TabGap);
		tabs[i].page->setupPositions(page);
	}
}

void InventoryScreen::tick()
{
	for (Tab& tab : tabs) tab.page->tick();
}

void InventoryScreen::render(int xm, int ym, float a)
{
	renderBackground(0);
	glDisable2(GL_DEPTH_TEST);
	glEnable2(GL_BLEND);

	// The panel covers the edges of all tabs but the chosen one
	for (Tab& tab : tabs)
		if (!tab.button->chosen) tab.button->render(minecraft, xm, ym);
	panelBackground->draw(Tesselator::instance, (float)panel.x, (float)panel.y);
	tabs[chosenTab].button->render(minecraft, xm, ym);
	closeButton.render(minecraft, xm, ym);

	page().render(xm, ym, a);

	glEnable2(GL_BLEND);
	minecraft->gui.renderToolBar(a, 1);
	minecraft->gui.renderOnSelectItemNameText(width, font, height - 16 - 3);

	const HoveredItem hovered = page().getHoveredItem();
	if (hovered.item && !hovered.item->isNull())
		nameTag.render(hovered.item->getName(), width);
	glEnable2(GL_DEPTH_TEST);
}

void InventoryScreen::removed()
{
	minecraft->gui.inventoryUpdated();
}

void InventoryScreen::buttonClicked(Button* button)
{
	if (button == &closeButton) {
		minecraft->setScreen(NULL);
		return;
	}
	for (int i = 0; i < (int)tabs.size(); ++i) {
		if (tabs[i].button.get() == button) {
			choose(i);
			return;
		}
	}
	page().buttonClicked(button);
}

void InventoryScreen::mouseClicked(int x, int y, int buttonNum)
{
	const int mouseX = Mouse::getX(), mouseY = Mouse::getY();
	if (minecraft->gui.isInside(mouseX, mouseY))
		minecraft->gui.handleClick(buttonNum, mouseX, mouseY);
	else
		super::mouseClicked(x, y, buttonNum);
}

void InventoryScreen::mouseScrolled(int x, int y, int scrollDelta)
{
	page().scrollBy(ScrollStep * scrollDelta);
}

void InventoryScreen::keyPressed(int key)
{
	const int hotbarSlot = key - '1';
	const int slot = page().getHoveredItem().slot;
	if (key == Keyboard::KEY_ESCAPE || key == Keyboard::KEY_E)
		minecraft->setScreen(NULL);
	else if (slot >= 0 && minecraft->gui.isItemSlot(hotbarSlot)) {
		minecraft->player->inventory->moveToHotbar(hotbarSlot, slot);
		minecraft->gui.flashSlot(hotbarSlot);
	}
	else super::keyPressed(key);
}
