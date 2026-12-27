#include "OptionsPage.h"
#include "OptionRow.h"
#include "ResetText.h"
#include "../PageScreen.h"
#include "../../components/QuestionWindow.h"
#include "../../components/rows/SectionTitle.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include <vector>

SectionTitle& OptionsPage::addSection(const std::string& titleId, int spaceAbove) {
    return rows.addChild(new SectionTitle(I18n::get(titleId), spaceAbove));
}

void OptionsPage::add(const Options::Option& option) {
    if (!minecraft.options.hideOption(&option)) rows.addChild(new OptionRow(&minecraft, &option));
}

void OptionsPage::addReset(OptionsReset::Page page, const std::string& questionId) {
    reset.emplace(minecraft.options, page);
    setAction(new HeaderButton(NewIcons::Reset, "options.reset")).onClick = [this, questionId] {
        std::vector<std::string> names;
        for (const Options::Option* option : reset->getChanges())
            names.push_back(I18n::get(option->getCaptionId()));
        askQuestion(
            screen, I18n::get(questionId), ResetText::describe(names), I18n::get("options.reset.restore"),
            ButtonColor::Green, [this] { reset->apply(); }
        );
    };
}

void OptionsPage::tick() {
    if (reset) action->active = !reset->getChanges().empty();
}
