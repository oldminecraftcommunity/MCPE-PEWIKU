#include "CopyWorldScreen.h"
#include "../../components/TextBox.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include "../../../../util/StringUtils.h"
#include "../../../../world/level/storage/LevelStorageSource.h"

CopyWorldScreen::CopyWorldScreen(const std::string& levelId)
    : FormScreen("copyWorldScreen.header"), levelId(levelId), action("copyWorldScreen.save", ButtonColor::Green) {
    action.onClick = [this] { save(); };
}

void CopyWorldScreen::init() {
    FieldRow& field = addField("createWorldScreen.levelName");
    nameBox = &field.add(new TextBox(I18n::get("selectWorld.newWorld"), 16));
    nameBox->name = I18n::get("createWorldScreen.levelName");
    field.setNote(I18n::get("copyWorldScreen.label"));
    tabOrder.push_back(nameBox);
    setAction(action);
    addBackToKeys();
}

void CopyWorldScreen::tick() {
    FormScreen::tick();
    action.active = !Util::stringTrim(nameBox->text).empty();
}

void CopyWorldScreen::save() {
    minecraft->getLevelSource()->renameLevel(levelId, Util::stringTrim(nameBox->text));
    close();
}

void CopyWorldScreen::close() {
    minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
}
