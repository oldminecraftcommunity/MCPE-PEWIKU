#include "EditWorldScreen.h"
#include "DeleteScreens.h"
#include "../../components/LabeledRow.h"
#include "../../components/TextBox.h"
#include "../../components/buttons/ToggleButton.h"
#include "../../style/GuiColors.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include "../../../../util/StringUtils.h"
#include "../../../../world/level/LevelSettings.h"

// The sky of "Always Day" stands at noon
constexpr int AlwaysDayTime = 5000;

EditWorldScreen::EditWorldScreen(const LevelSummary& world)
    : WorldFormScreen("createWorldScreen.header.editLocal", world.gameType), world(world) {}

void EditWorldScreen::init() {
    isLoaded = minecraft->getLevelSource()->getLevelData(world.id, levelData);

    nameBox = &addTextBox("createWorldScreen.levelName", world.name, MaxNameLength);
    nameBox->onInputEnd = [this] { rename(); };
    addGameTypes();

    alwaysDay = new ToggleButton(levelData.getStopTime() >= 0);
    alwaysDay->onClick = [this] {
        setAlwaysDay(alwaysDay->isOn);
        save();
    };
    alwaysDayRow =
        &rows.addChild(new LabeledRow(I18n::get("createWorldScreen.alwaysDay"), GuiColors::Label, alwaysDay));
    tabOrder.push_back(alwaysDay);

    TextBox& seed = addField("createWorldScreen.levelSeed").add(new TextBox(std::to_string(levelData.getSeed()), 32));
    seed.setReadOnly(true);

    TextButton& remove = addField("").add(new TextButton(I18n::get("deathScreen.deleteWorld"), ButtonColor::Red));
    remove.onClick = [this] { minecraft->setScreen(new DeleteWorldScreen(this->world)); };
    tabOrder.push_back(&remove);
    addBackToKeys();

    alwaysDayRow->visible = alwaysDay->active = gameType == GameType::Creative;
}

void EditWorldScreen::gameTypeChanged() {
    alwaysDayRow->visible = alwaysDay->active = gameType == GameType::Creative;
    if (gameType == GameType::Survival) setAlwaysDay(false);
    levelData.setGameType(gameType);
    save();
}

void EditWorldScreen::setAlwaysDay(bool isOn) {
    alwaysDay->isOn = isOn;
    levelData.setStopTime(isOn ? AlwaysDayTime : -1);
}

void EditWorldScreen::rename() {
    const std::string name = Util::stringTrim(nameBox->text);
    if (!name.empty() && name != levelData.getLevelName()) {
        levelData.setLevelName(name);
        save();
    }
    nameBox->text = levelData.getLevelName();
}

void EditWorldScreen::save() {
    if (isLoaded) minecraft->getLevelSource()->setLevelData(world.id, levelData);
}
