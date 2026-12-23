#include "OptionsItem.h"
#include "../../components/Slider.h"
#include "../../components/TextBox.h"
#include "../../components/buttons/ToggleButton.h"
#include "../../style/GuiColors.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"

static GuiControl* createToggle(Minecraft* minecraft, const Options::Option* option) {
    auto* toggle = new ToggleButton();
    toggle->onClick = [=] { minecraft->options.toggle(option, 1); };
    return toggle;
}

static GuiControl* createTextBox(Minecraft* minecraft, const Options::Option* option) {
    Options& options = minecraft->options;
    auto* box = new TextBox(options.getStringValue(option));
    box->setValidChars(TextBox::extendedASCII);
    box->name = box->hint = I18n::get(option->getCaptionId());
    box->onInputEnd = [&options, option, box] {
        options.set(option, box->text);
        box->text = options.getStringValue(option);
    };
    return box;
}

static GuiControl* createControl(Minecraft* minecraft, const Options::Option* option) {
    Options& options = minecraft->options;
    if (option == &Options::Option::NAME) return createTextBox(minecraft, option);
    if (option->isBoolean()) return createToggle(minecraft, option);
    if (option->isProgress())
        return new Slider(minecraft, option, options.getProgrssMin(option), options.getProgrssMax(option));
    return new Slider(minecraft, option, options.getValues(option));
}

OptionsItem::OptionsItem(Minecraft* minecraft, const Options::Option* option)
    : LabeledRow("", GuiColors::Hint, createControl(minecraft, option)), option(option) {
    if (option->isBoolean()) toggle = static_cast<ToggleButton*>(&control);
    tick(minecraft);
}

void OptionsItem::tick(Minecraft* minecraft) {
    Options& options = minecraft->options;
    label = options.getMessage(option);
    control.active = options.canModify(option);
    // Another control or the host can change it too
    if (toggle) toggle->isOn = options.getBooleanValue(option);
    LabeledRow::tick(minecraft);
}
