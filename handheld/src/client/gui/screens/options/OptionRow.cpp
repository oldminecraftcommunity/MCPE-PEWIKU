#include "OptionRow.h"
#include "../../components/ChoiceStrip.h"
#include "../../components/PageLayout.h"
#include "../../components/TextField.h"
#include "../../components/TextRow.h"
#include "../../components/rows/CaptionedRow.h"
#include "../../components/rows/SliderRow.h"
#include "../../components/rows/SliderRowLayout.h"
#include "../../components/rows/ToggleRow.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include "../../../renderer/LightColors.h"
#include <algorithm>
#include <cmath>
#include <vector>

using Option = Options::Option;

// The names of the values that are chosen on a strip, in the order of Options::getValues()
static std::vector<const char*> getChoice(const Option* option) {
    if (option == &Option::GUI_SIZE)
        return {"options.guiScale.small", "options.guiScale.normal", "options.guiScale.large"};
    if (option == &Option::TOUCH_BUTTON_SIZE)
        return {"options.touchButtonSize.small", "options.guiScale.normal", "options.touchButtonSize.large"};
    if (option == &Option::WALK_CONTROL) return {"options.walkControl.cross", "options.walkControl.stick"};
    return {};
}

OptionRow::OptionRow(Minecraft* minecraft, const Option* option, Place place)
    : options(minecraft->options), option(option) {
    Font& font = *minecraft->font;
    const std::string name = I18n::get(option->getCaptionId());
    const auto choice = getChoice(option);
    if (option == &Option::NAME)
        addField(font, name);
    else if (option->isBoolean())
        addToggle(name, place);
    else if (!choice.empty())
        addChoice(font, name, choice);
    else
        addSlider(name);
    if (option == &Option::USE_TOUCH_JOYPAD) addNote(font, I18n::get("options.usetouchpad.note"));
    refresh();
}

void OptionRow::addToggle(const std::string& name, Place place) {
    ToggleRow& row = addChild(new ToggleRow(name));
    row.leftInset = place == Place::Group ? PageLayout::NestedInset : PageLayout::OptionInset;
    row.rightInset = PageLayout::OptionInset;
    if (place == Place::Group) row.height = ToggleRow::HeightInGroup;
    row.onClick = [this] { options.toggle(option, 1); };
    refresh = [this, &row] {
        row.isOn = options.getBooleanValue(option);
        row.active = options.canModify(option);
    };
}

void OptionRow::addChoice(Font& font, const std::string& name, const std::vector<const char*>& valueIds) {
    auto* strip = new ChoiceStrip(font);
    for (const char* id : valueIds)
        strip->add({I18n::get(id)});
    strip->onChoose = [this](int index) { options.set(option, options.getValues(option)[index]); };
    addChild(new CaptionedRow(font, name, strip, CaptionedRow::InSettings));
    refresh = [this, strip] {
        const std::vector<int> values = options.getValues(option);
        strip->choose(int(std::find(values.begin(), values.end(), options.getIntValue(option)) - values.begin()));
        strip->setActive(options.canModify(option));
    };
}

void OptionRow::addSlider(const std::string& name) {
    const int steps = option->isProgress() ? 0 : (int)options.getValues(option).size();
    SliderRow& row = addChild(new SliderRow(name, steps));
    row.inset = PageLayout::OptionInset;
    row.describe = [this](const SliderRow& slider) { return describe(slider.getShare()); };
    const float minimum = options.getProgrssMin(option), range = options.getProgrssMax(option) - minimum;
    row.onChange = [this, &row, steps, minimum, range] {
        if (steps == 0)
            options.set(option, minimum + row.getShare() * range);
        else
            options.set(option, options.getValues(option)[row.getStep()]);
    };
    refresh = [this, &row, steps, minimum, range] {
        row.active = options.canModify(option);
        if (steps == 0) {
            row.setShare((options.getProgressValue(option) - minimum) / range);
            return;
        }
        const std::vector<int> values = options.getValues(option);
        row.setStep(int(std::find(values.begin(), values.end(), options.getIntValue(option)) - values.begin()));
    };
}

void OptionRow::addField(Font& font, const std::string& name) {
    auto* field = new TextField(options.getStringValue(option));
    field->setValidChars(TextBox::extendedASCII);
    field->hint = name;
    field->onInputEnd = [this, field] {
        options.set(option, field->text);
        field->text = options.getStringValue(option);
    };
    addChild(new CaptionedRow(font, name, field, CaptionedRow::InSettings));
    if (!options.canModify(option)) addNote(font, I18n::get("options.name.inGame"));
    refresh = [this, field] { field->setReadOnly(!options.canModify(option)); };
}

void OptionRow::addNote(Font& font, const std::string& text) {
    TextRow& note = addChild(new TextRow(font, text, Colors::Dim));
    note.inset = PageLayout::OptionInset;
    note.above = 0;
}

std::string OptionRow::describe(float share) const {
    if (option == &Option::RENDER_DISTANCE) {
        const std::vector<int> values = options.getValues(option);
        const int step = SliderRowLayout::nearestStep(share, (int)values.size());
        constexpr int Farthest = 256; // each next value is half as far
        return I18n::get("options.renderDistance." + std::to_string(Farthest >> values[step]));
    }
    if (option == &Option::GAMMA) {
        static constexpr const char* Names[] = {
            "options.gamma.min", "options.gamma.low", "options.gamma.normal", "options.gamma.high", "options.gamma.max"
        };
        return I18n::get(Names[SliderRowLayout::nearestStep(share, LightColors::Brightnesses)]);
    }
    const float minimum = options.getProgrssMin(option);
    const int value = (int)std::lround(minimum + share * (options.getProgrssMax(option) - minimum));
    if (option == &Option::FOV) return std::to_string(value) + "\xc2\xb0";
    if (option == &Option::PIXELS_PER_MILLIMETER) return std::to_string(value);
    return I18n::format("loadingScreen.percent", {std::to_string(std::lround(share * 100))});
}

void OptionRow::tick(Minecraft* minecraft) {
    refresh();
    GuiElementContainer::tick(minecraft);
}

void OptionRow::setupPositions() {
    height = 0;
    for (const auto& child : children) {
        child->x = x;
        child->y = y + height;
        child->width = width;
        child->setupPositions();
        height += child->height;
    }
}
