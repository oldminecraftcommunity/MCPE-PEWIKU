#include "ArmorPage.h"
#include "../../components/ControlState.h"
#include "../../components/FrameSprites.h"
#include "../../components/NinePatch.h"
#include "../../../player/LocalPlayer.h"
#include "../../../renderer/EntityShading.h"
#include "../../../renderer/entity/EntityRenderDispatcher.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../../platform/input/Mouse.h"
#include "../../../../util/Mth.h"
#include "../../../../world/entity/player/Inventory.h"
#include "../../../../world/item/ArmorItem.h"

static const int BodySlotSize = 20, BodySlotStep = 24;
static const float PlayerScale = 45;

ArmorPage::ArmorPage(Minecraft* minecraft)
:	InventoryPage(minecraft),
	slots(findArmor()),
	bodyButtons{ {0}, {1}, {2}, {3} },
	slotFrame(NinePatchFactory(minecraft->textures, "gui/spritesheet.png")
		.createSymmetrical(FrameSprites::Sunken, 3, 3, (float)BodySlotSize, (float)BodySlotSize))
{
	for (BlankButton& button : bodyButtons) buttons.push_back(&button);
}

ArmorPage::~ArmorPage() = default;

void ArmorPage::setupPositions(const IntRectangle& area)
{
	const int bodyWidth = BodySlotSize + 2 * Gap;
	listWell = IntRectangle(area.x, area.y, fitGrid((area.w - bodyWidth) / 2), area.h);
	const int bodyX = listWell.x + listWell.w + Gap;
	playerWell = IntRectangle(bodyX + BodySlotSize + Gap, area.y, area.w - listWell.w - bodyWidth, area.h);

	const int bodyHeight = BodySlotStep * (BodySlots - 1) + BodySlotSize;
	for (int i = 0; i < BodySlots; ++i) {
		BlankButton& button = bodyButtons[i];
		button.width = button.height = BodySlotSize;
		button.x = bodyX;
		button.y = area.y + (area.h - bodyHeight) / 2 + i * BodySlotStep;
	}
	pane = createGrid(this, listWell, (int)slots.size());
}

std::vector<int> ArmorPage::findArmor() const
{
	std::vector<int> found;
	Inventory* inventory = minecraft->player->inventory;
	for (int slot = Inventory::MAX_SELECTION_SIZE; slot < inventory->getContainerSize(); ++slot)
		if (ItemInstance::isArmorItem(inventory->getItem(slot))) found.push_back(slot);
	return found;
}

void ArmorPage::tick()
{
	// A new pane would take a held button for a new press
	const std::vector<int> found = findArmor();
	if (found != slots && !Mouse::isButtonDown(MouseAction::ACTION_LEFT)) {
		slots = found;
		pane = createGrid(this, listWell, (int)slots.size());
	}
	for (int i = 0; i < BodySlots; ++i)
		bodyButtons[i].active = ItemInstance::isArmorItem(minecraft->player->getArmor(i));
	pane->tick();
}

void ArmorPage::scrollBy(float distance)
{
	pane->scrollBy(0, distance);
}

void ArmorPage::buttonClicked(Button* button)
{
	takeOff(button->id);
}

void ArmorPage::takeOff(int bodySlot)
{
	Player* player = minecraft->player;
	ItemInstance* worn = player->getArmor(bodySlot);
	if (!worn) return;
	if (!player->inventory->add(worn)) player->drop(new ItemInstance(*worn), false);
	player->setArmor(bodySlot, NULL);
}

bool ArmorPage::addItem(const Touch::InventoryPane* pane, int index)
{
	Player* player = minecraft->player;
	const ItemInstance item = *player->inventory->getItem(slots[index]);
	const int bodySlot = ((ArmorItem*)item.getItem())->slot;

	// The free slot is for the armor that was worn
	player->inventory->clearSlot(slots[index]);
	takeOff(bodySlot);
	player->setArmor(bodySlot, &item);
	return true;
}

bool ArmorPage::isAllowed(int index)
{
	return ItemInstance::isArmorItem(minecraft->player->inventory->getItem(slots[index]));
}

std::vector<const ItemInstance*> ArmorPage::getItems(const Touch::InventoryPane* pane)
{
	std::vector<const ItemInstance*> items;
	for (int slot : slots) items.push_back(minecraft->player->inventory->getItem(slot));
	return items;
}

HoveredItem ArmorPage::getHoveredItem()
{
	for (int i = 0; i < BodySlots; ++i) {
		const BlankButton& button = bodyButtons[i];
		if (button.selected && button.active)
			return HoveredItem(minecraft->player->getArmor(i));
	}
	const int index = pane->getHoveredIndex();
	if (index < 0) return HoveredItem();
	return HoveredItem(minecraft->player->inventory->getItem(slots[index]), slots[index]);
}

void ArmorPage::render(int xm, int ym, float a)
{
	renderWell(listWell);
	pane->render(xm, ym, a);

	for (int i = 0; i < BodySlots; ++i) renderWornItem(i);

	renderWell(playerWell);
	renderPlayer(playerWell.x + playerWell.w / 2.0f, playerWell.y + playerWell.h * 7 / 8.0f);
}

void ArmorPage::renderWornItem(int bodySlot)
{
	const BlankButton& button = bodyButtons[bodySlot];
	const float x = button.x + 2.0f, y = button.y + 2.0f;
	drawInState(getControlState(true, button.held, button.selected && button.active), [&] {
		slotFrame->draw(Tesselator::instance, (float)button.x, (float)button.y);
	});
	glEnable2(GL_BLEND);

	const ItemInstance* item = minecraft->player->getArmor(bodySlot);
	if (item && !item->isNull()) {
		ItemRenderer::renderGuiItem(minecraft->textures, item, x, y);
		glDisable2(GL_TEXTURE_2D);
		ItemRenderer::renderGuiItemDecorations(item, x, y);
		glEnable2(GL_TEXTURE_2D);
	} else {
		// The outline of the armor
		minecraft->textures->loadAndBindTexture("gui/items.png");
		blit(x, y, 15 * 16, bodySlot * 16, 16.0f, 16.0f, 16, 16);
	}
}

void ArmorPage::renderPlayer(float x, float y)
{
	Player* player = minecraft->player;
	const float bodyRot = player->yBodyRot, yRot = player->yRot, xRot = player->xRot;
	const float walkPos = player->walkAnimPos, walkSpeed = player->walkAnimSpeed, walkSpeedO = player->walkAnimSpeedO;

	// The player walks in place and looks around
	const float time = static_cast<float>(getTimeS());
	const float yaw = Mth::atan(Mth::sin(time) / 4) * 20;
	const float pitch = Mth::atan(Mth::cos(time * 0.05f) / 4) * -20;
	player->yBodyRot = yaw;
	player->yRot = 2 * yaw;
	player->xRot = pitch;
	player->walkAnimSpeedO = player->walkAnimSpeed = 0.25f;
	player->walkAnimPos = time * player->walkAnimSpeed * SharedConstants::TicksPerSecond;

	// The flat parts of the screen are nearer than the model
	glClear(GL_DEPTH_BUFFER_BIT);
	glEnable2(GL_DEPTH_TEST);
	glPushMatrix2();
	glTranslatef2(x, y, -200.0f);
	glScalef2(-PlayerScale, PlayerScale, PlayerScale);
	glRotatef2(180.0f, 0.0f, 0.0f, 1.0f);
	if (minecraft->options.fancyGraphics) EntityShading::begin();
	glRotatef2(pitch, 1.0f, 0.0f, 0.0f);
	glTranslatef2(0.0f, player->heightOffset, 0.0f);

	EntityRenderDispatcher* renderer = EntityRenderDispatcher::getInstance();
	renderer->playerRotY = 180;
	renderer->render(player, 0, 0, 0, 0, 1);
	EntityShading::end();

	glPopMatrix2();
	glDisable2(GL_DEPTH_TEST);

	player->walkAnimPos = walkPos;
	player->walkAnimSpeed = walkSpeed;
	player->walkAnimSpeedO = walkSpeedO;
	player->yBodyRot = bodyRot;
	player->yRot = yRot;
	player->xRot = xRot;
}
