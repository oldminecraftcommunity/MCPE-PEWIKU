#include "FurnaceScreen.h"
#include "../../components/ControlState.h"
#include "../../components/FrameSprites.h"
#include "../../components/NinePatch.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../../locale/I18n.h"
#include "../../../../network/RakNetInstance.h"
#include "../../../../network/packet/ContainerSetSlotPacket.h"
#include "../../../../platform/input/Mouse.h"
#include "../../../../util/Mth.h"
#include "../../../../world/entity/player/Inventory.h"
#include "../../../../world/inventory/FurnaceMenu.h"
#include "../../../../world/item/crafting/FurnaceRecipes.h"
#include "../../../../world/level/Level.h"
#include "../../../../world/level/tile/entity/FurnaceTileEntity.h"

static const int SlotSize = 32;
static const int ArrowSpace = 40; // between the slots on the left and the result
static const int TextColor = 0xfff0f0f0;

FurnaceScreen::FurnaceScreen(Player* player, FurnaceTileEntity* furnace)
:	super(new FurnaceMenu(furnace)),
	player(player),
	furnace(furnace),
	ownFurnace(furnace->clientSideOnly ? furnace : nullptr),
	header(-1, I18n::get("furnaceScreen.header")),
	slotButtons{ {0}, {1}, {2} },
	ingredient(slotButtons[FurnaceTileEntity::SLOT_INGREDIENT]),
	fuel(slotButtons[FurnaceTileEntity::SLOT_FUEL]),
	result(slotButtons[FurnaceTileEntity::SLOT_RESULT]),
	chosenSlot(FurnaceTileEntity::SLOT_INGREDIENT)
{
}

FurnaceScreen::~FurnaceScreen()
{
}

void FurnaceScreen::init()
{
	buttons.push_back(&header);
	for (BlankButton& button : slotButtons) {
		button.width = button.height = SlotSize;
		buttons.push_back(&button);
	}
	super::init();

	NinePatchFactory atlas(minecraft->textures, "gui/spritesheet.png");
	slotBackground.reset(atlas.createSymmetrical(FrameSprites::Sunken, 3, 3, (float)SlotSize, (float)SlotSize));
	chosenSlotFrame.reset(atlas.createSymmetrical(IntRectangle(10, 42, 16, 16), 5, 5, SlotSize + 4.0f, SlotSize + 4.0f));
	inventorySlots = findUsableItems();
}

void FurnaceScreen::setupPositions()
{
	super::setupPositions();
	header.x = header.y = 0;
	header.width = width;
	createPane();

	const int left = pane->rect.x + pane->rect.w;
	const int space = (width - left - 2 * SlotSize - ArrowSpace) / 2;
	ingredient.x = fuel.x = left + space;
	result.x = width - space - SlotSize;
	ingredient.y = height * 35 / 100;
	fuel.y = ingredient.y + SlotSize + 20;
	result.y = (ingredient.y + fuel.y) / 2;
}

void FurnaceScreen::createPane()
{
	static const int Margin = 10;
	const int top = HeaderHeight + 6;
	const IntRectangle rect(Margin, top, Touch::InventoryPane::fitWidth(width / 2 - 2 * Margin), height - top - 8);
	pane.reset(new Touch::InventoryPane(this, minecraft, rect, (int)inventorySlots.size()));
}

std::vector<int> FurnaceScreen::findUsableItems() const
{
	std::vector<int> found;
	Inventory* inventory = player->inventory;
	for (int slot = inventory->getNumLinkedSlots(); slot < inventory->getContainerSize(); ++slot) {
		const ItemInstance* item = inventory->getItem(slot);
		if (item && (FurnaceTileEntity::isFuel(*item) || FurnaceRecipes::getInstance()->isFurnaceItem(item->id)))
			found.push_back(slot);
	}
	return found;
}

void FurnaceScreen::tick()
{
	// A new pane would take a held button for a new press
	const std::vector<int> found = findUsableItems();
	if (found != inventorySlots && !Mouse::isButtonDown(MouseAction::ACTION_LEFT)) {
		inventorySlots = found;
		createPane();
	}
	super::tick();
}

std::vector<Touch::InventoryPane*> FurnaceScreen::getPanes()
{
	return { pane.get() };
}

std::vector<const ItemInstance*> FurnaceScreen::getItems(const Touch::InventoryPane* pane)
{
	std::vector<const ItemInstance*> items;
	for (int slot : inventorySlots) items.push_back(player->inventory->getItem(slot));
	return items;
}

bool FurnaceScreen::isAllowed(int index)
{
	const ItemInstance* item = player->inventory->getItem(inventorySlots[index]);
	if (!item) return false;
	return chosenSlot == fuel.id ? FurnaceTileEntity::isFuel(*item) : FurnaceRecipes::getInstance()->isFurnaceItem(item->id);
}

bool FurnaceScreen::moveItem(const Touch::InventoryPane* pane, int index, int count)
{
	const int inventorySlot = inventorySlots[index];
	const ItemInstance* item = player->inventory->getItem(inventorySlot);
	const ItemInstance* target = furnace->getItem(chosenSlot);
	if (!item) return false;

	const bool isEmpty = furnace->isSlotEmpty(chosenSlot);
	if (!isEmpty && !ItemInstance::isStackable(item, target)) return false;
	const int present = isEmpty ? 0 : target->count;
	const int moved = Mth::Min(Mth::Min(count, item->count), item->getMaxStackSize() - present);
	if (moved <= 0) return false;

	ItemInstance stack(*item);
	stack.count = present + moved;
	furnace->setItem(chosenSlot, &stack);
	player->inventory->removeItem(inventorySlot, moved);
	sendSlot(chosenSlot);
	return true;
}

void FurnaceScreen::takeOut(int slot)
{
	if (furnace->isSlotEmpty(slot)) return;
	ItemInstance taken = *furnace->getItem(slot);
	ItemInstance nothing;
	furnace->setItem(slot, &nothing);
	sendSlot(slot);

	player->inventory->add(&taken);
	if (taken.count > 0) player->drop(new ItemInstance(taken), false);
}

void FurnaceScreen::sendSlot(int slot)
{
	if (!minecraft->level->isClientSide) return;
	ContainerSetSlotPacket packet(menu->containerId, slot, *furnace->getItem(slot));
	minecraft->raknetInstance->send(packet);
}

void FurnaceScreen::buttonClicked(Button* button)
{
	// The first click chooses a slot, the next one empties it. The result cannot be chosen.
	if (button == &result || ((button == &ingredient || button == &fuel) && button->id == chosenSlot))
		takeOut(button->id);
	else if (button == &ingredient || button == &fuel)
		chosenSlot = button->id;
	else
		super::buttonClicked(button);
}

void FurnaceScreen::mouseClicked(int x, int y, int buttonNum)
{
	super::mouseClicked(x, y, buttonNum);
	if (buttonNum != MouseAction::ACTION_RIGHT) return;
	for (BlankButton& button : slotButtons)
		if (button.isInside(x, y)) takeOut(button.id);
}

ItemInstance FurnaceScreen::getResult() const
{
	if (!furnace->isSlotEmpty(result.id)) return *furnace->getItem(result.id);
	if (furnace->isSlotEmpty(ingredient.id)) return ItemInstance();
	return FurnaceRecipes::getInstance()->getResult(furnace->getItem(ingredient.id)->id);
}

const ItemInstance* FurnaceScreen::getHoveredItem()
{
	for (const BlankButton& button : slotButtons)
		if (button.selected) return furnace->getItem(button.id);
	return super::getHoveredItem();
}

void FurnaceScreen::renderContent()
{
	for (const BlankButton& button : slotButtons) renderSlot(button);
	renderProgress();

	Font* font = minecraft->font;
	font->drawShadow(I18n::get("furnaceScreen.input"), ingredient.x + 2.0f, ingredient.y - 12.0f, TextColor);
	font->drawShadow(I18n::get("furnaceScreen.fuel"), fuel.x + 4.0f, fuel.y + SlotSize + 3.0f, TextColor);
	font->drawShadow(I18n::get("furnaceScreen.result"), (float)result.x, result.y - 10.0f, TextColor);

	const ItemInstance item = getResult();
	if (item.isNull()) return;
	if (furnace->isSlotEmpty(result.id))
		ItemRenderer::renderGuiItem(minecraft->textures, &item, result.x + 8.0f, result.y + 8.0f, 16, 0.5f);
	const float textWidth = (float)Mth::Min(90, width - result.x + 20);
	font->drawWordWrap(I18n::getDescriptionString(item), result.x - 24.0f, result.y + SlotSize + 6.0f, textWidth, TextColor);
}

void FurnaceScreen::renderSlot(const BlankButton& button)
{
	const float x = (float)button.x, y = (float)button.y;
	drawInState(getControlState(true, button.held, button.selected), [&] {
		slotBackground->draw(Tesselator::instance, x, y);
	});
	glEnable2(GL_BLEND);
	if (button.id == chosenSlot) chosenSlotFrame->draw(Tesselator::instance, x - 2, y - 2);

	if (furnace->isSlotEmpty(button.id)) return;
	const ItemInstance* item = furnace->getItem(button.id);
	ItemRenderer::renderGuiItem(minecraft->textures, item, x + 8, y + 8);
	minecraft->gui.renderSlotText(item, x + 3, y + 3, true, true);
}

void FurnaceScreen::renderProgress()
{
	const int y = result.y + 8;
	const int flameX = ingredient.x + 8, arrowX = ingredient.x + ArrowSpace;
	const int flame = furnace->getLitProgress(14) + 2;
	const int arrow = furnace->getBurnProgress(24);

	minecraft->textures->loadAndBindTexture("gui/spritesheet.png");
	blit(flameX, y, 80, 40, 16, 16, 32, 32);
	blit(flameX, y + 16 - flame, 112, 72 - 2 * flame, 16, flame, 32, 2 * flame);
	blit(arrowX, y, 144, 40, 24, 16, 48, 32);
	blit(arrowX, y, 144, 72, arrow, 16, 2 * arrow, 32);
}
