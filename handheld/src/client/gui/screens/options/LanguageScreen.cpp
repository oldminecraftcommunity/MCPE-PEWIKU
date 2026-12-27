#include "LanguageScreen.h"
#include "../../Font.h"
#include "../../components/rows/PlateSkin.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include <map>

namespace {

// Only the chosen language has a plate
class LanguageRow : public Button
{
public:
    explicit LanguageRow(const std::string& name) : Button(0, 26), name(name) {}

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override {
        const IntRectangle plate(x, y + 1, width, height - 2);
        if (chosen)
            PlateSkin::draw(minecraft, plate);
        else if (state != ControlState::Normal)
            fill(plate, Colors::RowHover);
    }
    void renderFace(Minecraft* minecraft, ControlState state) override {
        const int color = state == ControlState::Normal ? (int)Colors::Text : Colors::White;
        drawCenteredString(minecraft->font, name, x + width / 2, y + (height - 8) / 2, color);
    }

private:
    const std::string name;
};

} // namespace

LanguageScreen::LanguageScreen() : MenuScreen("options.language") {}

void LanguageScreen::init() {
    // Sorted by the native names: the order stays the same when the language changes
    std::map<std::string, std::string> sorted;
    for (const auto& language : I18n::getLanguages())
        sorted[language.name + " (" + language.region + ")"] = language.code;

    for (const auto& entry : sorted) {
        const int index = (int)rows.size();
        Button& row = languages.addChild(new LanguageRow(entry.first));
        row.onClick = [this, index] { choose(index); };
        row.chosen = entry.second == I18n::getCurrentLanguage().code;
        if (row.chosen) chosenRow = index;
        rows.push_back({&row, entry.second});
    }
    list = &languages;
}

void LanguageScreen::setupPositions() {
    MenuScreen::setupPositions();
    int longestLabel = 0;
    for (const auto& language : I18n::getLanguages())
        longestLabel = Mth::Max(longestLabel, font->width(language.name + " (" + language.region + ")"));
    languages.place(PageLayout::calculate(width, height, false, {0, 0, longestLabel + 10}));
    showChosen();
}

// Together with its neighbours, away from the shaded edges of the list
void LanguageScreen::showChosen() {
    if (chosenRow > 0) languages.scrollTo(*rows[chosenRow - 1].button);
    if (chosenRow + 1 < (int)rows.size()) languages.scrollTo(*rows[chosenRow + 1].button);
}

void LanguageScreen::choose(int index) {
    if (index == chosenRow || !I18n::chooseLanguage(rows[index].code)) return;
    rows[chosenRow].button->chosen = false;
    chosenRow = index;
    rows[index].button->chosen = true;
    minecraft->options.language = rows[index].code;
    minecraft->options.save();
    // The title and "Back" are already in the new language
    MenuScreen::setupPositions();
}

void LanguageScreen::keyPressed(int key) {
    const Options& options = minecraft->options;
    const int count = (int)rows.size();
    if (key == options.keyMenuOk.key) {
        close();
    } else if (key == options.keyMenuNext.key || key == options.keyMenuPrevious.key) {
        choose((chosenRow + (key == options.keyMenuNext.key ? 1 : count - 1)) % count);
        showChosen();
    } else {
        MenuScreen::keyPressed(key);
    }
}

void LanguageScreen::close() {
    minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
}
