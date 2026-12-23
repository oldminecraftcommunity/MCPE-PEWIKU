#include "CreateWorldScreen.h"
#include "../ProgressScreen.h"
#include "../../components/TextBox.h"
#include "../../components/buttons/ChoiceButton.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include "../../../../util/StringUtils.h"
#include "../../../../world/level/LevelSettings.h"
#include "../../../../world/level/storage/LevelStorageSource.h"

constexpr int MaxSeedLength = 32;

CreateWorldScreen::CreateWorldScreen()
    : WorldFormScreen("createWorldScreen.header.local", GameType::Survival),
      action("playscreen.create", ButtonColor::Green) {
    action.onClick = [this] { create(); };
}

void CreateWorldScreen::init() {
    nameBox = &addTextBox("createWorldScreen.levelName", I18n::get("selectWorld.newWorld"), MaxNameLength);
    addGameTypes();
    addWorldTypes();
    seedBox = &addTextBox("createWorldScreen.levelSeed", "", MaxSeedLength, "createWorldScreen.seedHint");
    setAction(action);
    addBackToKeys();
    gameTypeChanged();
}

void CreateWorldScreen::addWorldTypes() {
    FieldRow& types = addField("createWorldScreen.worldType");
    types.add(new ChoiceButton(I18n::get("generator.old"))).chosen = true;
    // The game cannot make these yet
    types.add(new ChoiceButton(I18n::get("generator.infinite"))).lock();
    types.add(new ChoiceButton(I18n::get("generator.flat"))).lock();
}

void CreateWorldScreen::gameTypeChanged() {
    gameTypes->setNote(
        I18n::get(
            gameType == GameType::Survival ? "createWorldScreen.gameMode.survival.desc"
                                           : "createWorldScreen.gameMode.creative.desc"
        )
    );
}

void CreateWorldScreen::create() {
    std::string name = Util::stringTrim(nameBox->text);
    if (name.empty()) name = I18n::get("selectWorld.newWorld");
    const std::string id = minecraft->getLevelSource()->createUniqueLevelId(name);
    minecraft->selectLevel(id, name, LevelSettings(LevelSettings::parseSeed(seedBox->text), gameType));
    minecraft->hostMultiplayer();
    minecraft->setScreen(new ProgressScreen(Loading::Purpose::NewWorld, name));
}
