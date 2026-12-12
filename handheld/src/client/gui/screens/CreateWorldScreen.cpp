#include "CreateWorldScreen.h"
#include "AddExternalServerScreen.h"
#include "ProgressScreen.h"
#include "WorldDeleteScreen.h"
#include "../Font.h"
#include "../../Minecraft.h"
#include "../../../locale/I18n.h"
#include "../../../platform/input/Keyboard.h"
#include "../../../platform/time.h"
#include "../../../util/StringUtils.h"
#include "../../../world/level/LevelSettings.h"
#include <cstdio>

// The sky of "Always Day" stands at noon
static const int ALWAYS_DAY_TIME = 5000;

CreateWorldScreen::CreateWorldScreen()
:	CreateWorldScreen(false, LevelSummary())
{
}

CreateWorldScreen::CreateWorldScreen(const LevelSummary& world)
:	CreateWorldScreen(true, world)
{
}

CreateWorldScreen::CreateWorldScreen(bool isEditing, const LevelSummary& world)
:	isEditing(isEditing),
	world(world),
	gameType(isEditing ? world.gameType : GameType::Default),
	header(0, ""),
	back(1),
	action(2, true),
	addServer(3),
	nameBox(isEditing ? world.name : "My World", 16),
	seedBox("", 32),
	survival(4, &selectedMode),
	creative(5, &selectedMode),
	oldType(6, &selectedType),
	infiniteType(7, &selectedType),
	flatType(8, &selectedType),
	alwaysDay(false),
	create(9, ""),
	selectedMode(nullptr),
	selectedType(&oldType)
{
	infiniteType.active = flatType.active = false;
}

void CreateWorldScreen::init() {
	header.msg = I18n::get(isEditing ? "createWorldScreen.header.editLocal" : "createWorldScreen.header.local");
	nameBox.name = I18n::get("createWorldScreen.levelName");
	seedBox.name = I18n::get("createWorldScreen.levelSeed");
	survival.msg = I18n::get("createWorldScreen.gameMode.survival");
	creative.msg = I18n::get("createWorldScreen.gameMode.creative");
	oldType.msg = I18n::get("generator.old");
	infiniteType.msg = I18n::get("generator.infinite");
	flatType.msg = I18n::get("generator.flat");
	create.msg = I18n::get(isEditing ? "createWorldScreen.action.editLocal" : "createWorldScreen.action.local");
	create.active = !isEditing;
	if (isEditing) action.textColor = 0xffff0000;

	panel.setBackground(minecraft, "gui/spritesheet.png", IntRectangle(34, 43, 14, 14), 3, 3);
	for (CategoryButton* button : { &survival, &creative, &oldType, &infiniteType, &flatType })
		button->init(minecraft, IntRectangle(8, 32, 8, 8), IntRectangle(0, 32, 8, 7));

	ImageDef toggle;
	toggle.name = "gui/touchgui.png";
	toggle.setSrc(IntRectangle(160, 206, 38, 20));
	toggle.width = 38;
	toggle.height = 20;
	alwaysDay.setImageDef(toggle, true);

	addServer.init(minecraft, "gui/gui.png", IntRectangle(194, 21, 10, 10), 10, 10);
	addServer.width = addServer.height = back.height;

	if (isEditing) {
		isLoaded = minecraft->getLevelSource()->getLevelData(world.id, levelData);
		alwaysDay.setValue(levelData.getStopTime() >= 0);
		seedBox.text = std::to_string(levelData.getSeed());
		seedBox.setReadOnly(true);
	}
	addServer.setActiveAndVisibility(!isEditing);
	textBoxes = { &nameBox, &seedBox };
	buttons = { &header, &back, &action, &addServer, &survival, &creative,
		&oldType, &infiniteType, &flatType, &alwaysDay, &create };
	setGameType(gameType);
	setAdvanced(false);
	tabButtonIndex = isEditing ? 0 : 2;
}

void CreateWorldScreen::setGameType(int type) {
	gameType = type;
	selectedMode = type == GameType::Survival ? &survival : &creative;
	alwaysDay.setActiveAndVisibility(isEditing && type == GameType::Creative);
	updateTabButtons();
}

void CreateWorldScreen::setAdvanced(bool isOn) {
	isAdvanced = isOn;
	action.toggled = isOn;
	seedBox.setActiveAndVisibility(isOn || isLoaded);
	oldType.setActiveAndVisibility(isOn);
	infiniteType.visible = flatType.visible = isOn;
	setupPositions();
}

void CreateWorldScreen::updateTabButtons() {
	tabButtons = { &survival, &creative };
	tabButtons.push_back(isEditing ? (alwaysDay.active ? (Button*)&alwaysDay : &back) : &create);
	if (tabButtons.back() != &back) tabButtons.push_back(&back);
	tabButtons.push_back(&action);
}

void CreateWorldScreen::setupPositions() {
	const int half = height / 2;
	back.setMsg(minecraft, "gui.back", width);
	action.setMsg(minecraft, isEditing ? "createWorldScreen.delete" : "createWorldScreen.advanced", width);
	addServer.x = action.x - 4 - addServer.width;
	addServer.y = action.y;
	header.width = width;
	header.height = back.height + 8;

	nameBox.x = 10;
	seedBox.x = width / 2 + 4;
	nameBox.y = seedBox.y = 51;

	create.x = width / 2;
	create.y = half + 46;
	create.width = (int)(width * 0.43478f);

	survival.width = creative.width = (width / 2 - 20) / 2;
	survival.height = creative.height = isAdvanced ? 20 : 26;
	survival.y = creative.y = isAdvanced ? half + 50 : half + 10;
	survival.x = 10;
	creative.x = survival.x + survival.width + 2;

	int x = 12;
	for (Button* type : { &oldType, &infiniteType, &flatType }) {
		type->x = x;
		type->y = half + 10;
		type->width = survival.width + 5;
		type->height = 20;
		x += type->width + 5;
	}

	alwaysDay.x = creative.x + creative.width - alwaysDay.width;
	alwaysDay.y = create.y;

	panel.x = 5;
	panel.y = 36;
	panel.width = width - 10;
	panel.height = create.y + create.height + 5 - panel.y;
}

void CreateWorldScreen::render(int xm, int ym, float a) {
	renderMenuBackground();
	panel.render(minecraft, xm, ym);

	const int white = 0xffffffff;
	const int half = height / 2;
	drawString(font, nameBox.name, 11, 41, white);
	drawString(font, I18n::get("createWorldScreen.gameMode"), 11, isAdvanced ? half + 34 : half - 2, white);
	nameBox.render(minecraft, xm, ym);
	if (seedBox.visible) {
		drawString(font, seedBox.name, seedBox.x + 1, 41, white);
		seedBox.render(minecraft, xm, ym);
	}
	if (isAdvanced) {
		drawString(font, I18n::get("createWorldScreen.worldType"), 11, half - 2, white);
	} else {
		const char* description = gameType == GameType::Survival
			? "createWorldScreen.gameMode.survival.desc" : "createWorldScreen.gameMode.creative.desc";
		const float x = width / 2 - 3.f;
		font->drawWordWrap(I18n::get(description), x, half - 2.f, width - x - 10, white);
	}
	if (alwaysDay.visible)
		drawString(font, I18n::get("createWorldScreen.alwaysDay"), 11, alwaysDay.y + 6, white);

	Screen::render(xm, ym, a);
}

void CreateWorldScreen::buttonClicked(Button* button) {
	if (button == &back) {
		handleBackEvent(false);
	} else if (button == &action) {
		if (isEditing) minecraft->setScreen(new WorldDeleteScreen(world));
		else setAdvanced(!isAdvanced);
	} else if (button == &addServer) {
		minecraft->setScreen(new AddExternalServerScreen());
	} else if (button == &survival || button == &creative) {
		const int type = button == &survival ? GameType::Survival : GameType::Creative;
		if (type == gameType) return;
		setGameType(type);
		levelData.setGameType(type);
		levelData.setSpawnMobs(type != GameType::Creative);
		if (type == GameType::Survival) setAlwaysDay(false);
		saveWorld();
	} else if (button == &alwaysDay) {
		setAlwaysDay(!alwaysDay.isSet());
		saveWorld();
	} else if (button == &create) {
		createWorld();
	}
}

void CreateWorldScreen::setAlwaysDay(bool isOn) {
	alwaysDay.setValue(isOn);
	levelData.setStopTime(isOn ? ALWAYS_DAY_TIME : -1);
}

void CreateWorldScreen::textBoxUpdated(TextBox* box) {
	if (isEditing && box == &nameBox) renameWorld();
}

void CreateWorldScreen::renameWorld() {
	nameBox.text = Util::stringTrim(nameBox.text);
	if (nameBox.text.empty()) nameBox.text = levelData.getLevelName();
	if (nameBox.text == levelData.getLevelName()) return;
	levelData.setLevelName(nameBox.text);
	saveWorld();
}

void CreateWorldScreen::saveWorld() {
	if (isLoaded) minecraft->getLevelSource()->setLevelData(world.id, levelData);
}

int CreateWorldScreen::getSeed() const {
	const std::string text = Util::stringTrim(seedBox.text);
	int seed;
	if (text.empty()) return (int)getEpochTimeS();
	if (sscanf(text.c_str(), "%d", &seed) == 1) return seed;
	return Util::hashCode(text);
}

void CreateWorldScreen::createWorld() {
	std::string name = Util::stringTrim(nameBox.text);
	if (name.empty()) name = "Level";
	const std::string id = minecraft->getLevelSource()->createUniqueLevelId(name);
	minecraft->selectLevel(id, name, LevelSettings(getSeed(), gameType));
	minecraft->hostMultiplayer();
	minecraft->setScreen(new ProgressScreen());
}

void CreateWorldScreen::keyPressed(int key) {
	if (key == Keyboard::KEY_ESCAPE) handleBackEvent(false);
	else Screen::keyPressed(key);
}

bool CreateWorldScreen::handleBackEvent(bool isDown) {
	if (!isDown && !blurTextBox())
		minecraft->screenChooser.setScreen(SCREEN_PLAY);
	return true;
}
