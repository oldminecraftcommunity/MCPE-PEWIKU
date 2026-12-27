#include "CopyWorldScreen.h"
#include "../../components/TextField.h"
#include "../../components/rows/CaptionedRow.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include "../../../../util/StringUtils.h"
#include "../../../../world/level/storage/LevelStorageSource.h"

CopyWorldScreen::CopyWorldScreen(const std::string& levelId)
    : FormScreen("copyWorldScreen.header"), levelId(levelId), action("copyWorldScreen.save", ButtonColor::Green) {
    action.onClick = [this] { save(); };
}

void CopyWorldScreen::init() {
    rows.endSpace = PageLayout::EndSpace + 3;
    nameField = new TextField(I18n::get("selectWorld.newWorld"));
    const std::string caption = I18n::get("createWorldScreen.levelName");
    CaptionedRow& row = rows.addChild(new CaptionedRow(*font, caption, nameField, CaptionedRow::InForm));
    row.setNote(I18n::get("copyWorldScreen.label"));
    tabOrder.push_back(nameField);
    setAction(action);
    addBackToKeys();
}

void CopyWorldScreen::tick() {
    FormScreen::tick();
    action.active = !Util::stringTrim(nameField->text).empty();
}

void CopyWorldScreen::save() {
    minecraft->getLevelSource()->renameLevel(levelId, Util::stringTrim(nameField->text));
    close();
}

void CopyWorldScreen::close() {
    minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
}
