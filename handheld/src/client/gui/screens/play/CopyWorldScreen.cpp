#include "CopyWorldScreen.h"
#include "WorldForm.h"
#include "../../components/TextField.h"
#include "../../components/rows/CaptionedRow.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include "../../../../util/StringUtils.h"
#include "../../../../world/level/storage/LevelStorageSource.h"

CopyWorldScreen::CopyWorldScreen(const std::string& levelId)
    : PageScreen("copyWorldScreen.header", PageLayout::Form), levelId(levelId) {}

void CopyWorldScreen::init() {
    auto page = std::make_shared<Page>(*this, "copyWorldScreen.header");
    nameField = new TextField(I18n::get("selectWorld.newWorld"), WorldForm::MaxNameLength);
    page->addSpace(3);
    page->addField("createWorldScreen.levelName", nameField).setNote(I18n::get("copyWorldScreen.label"));
    page->setAction(new HeaderButton("copyWorldScreen.save", ButtonColor::Green)).onClick = [this] { save(); };
    page->startsAtAction = true;
    open(page);
}

void CopyWorldScreen::tick() {
    PageScreen::tick();
    getPage().action->active = !Util::stringTrim(nameField->text).empty();
}

void CopyWorldScreen::save() {
    minecraft->getLevelSource()->renameLevel(levelId, Util::stringTrim(nameField->text));
    close();
}

void CopyWorldScreen::close() {
    minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
}
