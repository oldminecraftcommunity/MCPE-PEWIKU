#include "WorldForm.h"
#include "../PageScreen.h"
#include "../world/RulesPage.h"
#include "../world/WorldRows.h"
#include "../../components/TextField.h"
#include "../../components/rows/CaptionedRow.h"
#include "../../components/rows/LinkRow.h"
#include "../../../../locale/I18n.h"

constexpr int DifficultyHeight = 31;

WorldForm::WorldForm(PageScreen& screen, const std::string& titleId, WorldSettings& world)
    : Page(screen, titleId), world(world) {
    addSpace(3);
}

TextField& WorldForm::addNameField(const std::string& name) {
    auto* field = new TextField(name, MaxNameLength);
    addField("createWorldScreen.levelName", field);
    return *field;
}

CaptionedRow& WorldForm::addGameTypes() {
    auto* gameTypes = new GameTypeStrip(font, world, true);
    const std::string caption = I18n::get("createWorldScreen.gameMode");
    return rows.addChild(new CaptionedRow(font, caption, gameTypes, CaptionedRow::InForm));
}

void WorldForm::addDifficulty() {
    rows.addChild(new DifficultyRow(world)).height = DifficultyHeight;
}

LinkRow& WorldForm::addRules() {
    LinkRow& rules = rows.addChild(new LinkRow(NewIcons::Rules, I18n::get("gamerules.header")));
    rules.onClick = [this] { screen.open(std::make_shared<RulesPage>(screen, world)); };
    return rules;
}
