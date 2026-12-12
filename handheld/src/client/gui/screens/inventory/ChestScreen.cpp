#include "ChestScreen.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../../locale/I18n.h"
#include "../../../../network/RakNetInstance.h"
#include "../../../../network/packet/ContainerSetSlotPacket.h"
#include "../../../../util/Mth.h"
#include "../../../../world/entity/player/Inventory.h"
#include "../../../../world/inventory/ContainerMenu.h"
#include "../../../../world/level/Level.h"
#include "../../../../world/level/tile/entity/ChestTileEntity.h"
#include <algorithm>

static const float FlightSeconds = 0.3f;

ChestScreen::ChestScreen(Player* player, ChestTileEntity* chest)
:	super(new ContainerMenu(chest, chest->runningId)),
	player(player),
	chest(chest),
	playerHeader(-1, I18n::get("chestScreen.header.player")),
	chestHeader(-1, I18n::get("chestScreen.header.small"))
{
}

ChestScreen::~ChestScreen()
{
	if (chest->clientSideOnly) delete chest;
}

void ChestScreen::init()
{
	buttons.push_back(&playerHeader);
	buttons.push_back(&chestHeader);
	super::init();
}

void ChestScreen::removed()
{
	//TODO-PORT: Local trigger for chest sound/animation until networking is ported
	chest->stopOpen();
}

void ChestScreen::setupPositions()
{
	super::setupPositions();
	const int half = width / 2;
	chestHeader.x = half;
	playerHeader.x = playerHeader.y = chestHeader.y = 0;
	playerHeader.width = half;
	chestHeader.width = width - half;

	const int paneWidth = Touch::InventoryPane::fitWidth(half - 5), top = HeaderHeight + 4;
	IntRectangle rect((half - paneWidth) / 2, top, paneWidth, height - top - 6);
	const int playerSlots = player->inventory->getContainerSize() - player->inventory->getNumLinkedSlots();
	playerPane.reset(new Touch::InventoryPane(this, minecraft, rect, playerSlots));
	rect.x += half;
	chestPane.reset(new Touch::InventoryPane(this, minecraft, rect, chest->getContainerSize()));
}

std::vector<Touch::InventoryPane*> ChestScreen::getPanes()
{
	return { playerPane.get(), chestPane.get() };
}

std::vector<const ItemInstance*> ChestScreen::getItems(const Touch::InventoryPane* pane)
{
	const bool isPlayer = pane == playerPane.get();
	FillingContainer* container = chest;
	if (isPlayer) container = player->inventory;

	std::vector<const ItemInstance*> items;
	const int cells = isPlayer ? container->getContainerSize() - container->getNumLinkedSlots() : chest->getContainerSize();
	for (int i = 0; i < cells; ++i)
		items.push_back(container->getItem(i + container->getNumLinkedSlots()));
	return items;
}

bool ChestScreen::moveItem(const Touch::InventoryPane* pane, int index, int count)
{
	const bool toChest = pane == playerPane.get();
	FillingContainer* from = chest;
	FillingContainer* to = player->inventory;
	Touch::InventoryPane* fromPane = chestPane.get();
	Touch::InventoryPane* toPane = playerPane.get();
	if (toChest) {
		std::swap(from, to);
		std::swap(fromPane, toPane);
	}

	const int slot = index + from->getNumLinkedSlots();
	const ItemInstance* item = from->getItem(slot);
	if (!item || item->isNull()) return false;

	std::vector<ItemInstance> before;
	for (const ItemInstance* target : getItems(toPane))
		before.push_back(target ? *target : ItemInstance());

	const int wanted = Mth::Min(count, item->count);
	ItemInstance moving(*item);
	moving.count = wanted;
	to->add(&moving);
	const int moved = wanted - moving.count;
	if (moved <= 0) return false;

	const ItemInstance icon(*item);
	from->removeItem(slot, moved);
	if (!toChest) sendChestSlot(slot);

	const std::vector<const ItemInstance*> after = getItems(toPane);
	for (int i = 0; i < (int)after.size(); ++i) {
		if (ItemInstance::matchesNulls(&before[i], after[i])) continue;
		addFlyingItem(icon, *fromPane, index, *toPane, i);
		if (toChest) sendChestSlot(i);
	}
	return true;
}

void ChestScreen::sendChestSlot(int slot)
{
	if (!minecraft->level->isClientSide) return;
	const ItemInstance* item = chest->getItem(slot);
	ContainerSetSlotPacket packet(menu->containerId, slot, item ? *item : ItemInstance());
	minecraft->raknetInstance->send(packet);
}

void ChestScreen::addFlyingItem(const ItemInstance& item, Touch::InventoryPane& from, int fromIndex, Touch::InventoryPane& to, int toIndex)
{
	ScrollingPane::GridItem source, target;
	from.getGridItemFor_slow(fromIndex, source);
	to.getGridItemFor_slow(toIndex, target);
	flyingItems.push_back({ item, getTimeS(), source.xf, source.yf, target.xf, target.yf });
}

void ChestScreen::renderContent()
{
	const double now = getTimeS();
	flyingItems.erase(std::remove_if(flyingItems.begin(), flyingItems.end(), [now](const FlyingItem& flying) {
		return now - flying.startTime > FlightSeconds;
	}), flyingItems.end());
	if (flyingItems.empty()) return;

	const IntRectangle& left = playerPane->rect;
	const IntRectangle& right = chestPane->rect;
	glEnable2(GL_SCISSOR_TEST);
	minecraft->gui.setScissorRect(IntRectangle(left.x, left.y, right.x + right.w - left.x, left.h));
	for (const FlyingItem& flying : flyingItems) {
		const float progress = (float)(now - flying.startTime) / FlightSeconds;
		const float x = Mth::lerp(flying.fromX, flying.toX, progress * progress);
		const float y = Mth::lerp(flying.fromY, flying.toY, progress * progress);
		ItemRenderer::renderGuiItem(minecraft->textures, &flying.item, x + 5, y + 5);
	}
	glDisable2(GL_SCISSOR_TEST);
}
