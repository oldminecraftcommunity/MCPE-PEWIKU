#include "WorldFormScreen.h"
#include "../../components/buttons/ChoiceButton.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include "../../../../world/item/Item.h"
#include "../../../../world/level/LevelSettings.h"
#include "../../../../world/level/tile/Tile.h"

WorldFormScreen::WorldFormScreen(const std::string& titleId, int gameType) : FormScreen(titleId), gameType(gameType) {}

void WorldFormScreen::addGameTypes() {
    gameTypes = &addField("createWorldScreen.gameMode");
    survival = &gameTypes->add(
        new ChoiceButton(I18n::get("createWorldScreen.gameMode.survival"), ItemInstance(Item::sword_iron))
    );
    creative = &gameTypes->add(
        new ChoiceButton(I18n::get("createWorldScreen.gameMode.creative"), ItemInstance(Tile::redBrick))
    );
    survival->onClick = [this] { chooseGameType(GameType::Survival); };
    creative->onClick = [this] { chooseGameType(GameType::Creative); };
    survival->chosen = gameType == GameType::Survival;
    creative->chosen = !survival->chosen;
    tabOrder.push_back(survival);
    tabOrder.push_back(creative);
}

void WorldFormScreen::chooseGameType(int type) {
    if (type == gameType) return;
    gameType = type;
    survival->chosen = type == GameType::Survival;
    creative->chosen = !survival->chosen;
    gameTypeChanged();
    // The rows can have other heights now
    setupPositions();
}

void WorldFormScreen::close() {
    minecraft->screenChooser.setScreen(SCREEN_PLAY);
}
