#pragma once

#include "../../components/GuiElementContainer.h"
#include "../../../Options.h"
#include <functional>

class ToggleRow;

// An option with the control that fits its type: a switch, a choice, a slider or a field. Another control can change
// the option too, the row follows it. Splitting the controls has a note under its switch.
class OptionRow : public GuiElementContainer
{
public:
    enum class Place { Section, Group };

    OptionRow(Minecraft* minecraft, const Options::Option* option, Place place = Place::Section);

    void tick(Minecraft* minecraft) override;
    void setupPositions() override;

private:
    void addToggle(const std::string& name, Place place);
    void addChoice(Font& font, const std::string& name, const std::vector<const char*>& valueIds);
    void addSlider(const std::string& name);
    void addField(Font& font, const std::string& name);
    void addNote(Font& font, const std::string& text);
    std::string describe(float share) const;

    Options& options;
    const Options::Option* option;
    std::function<void()> refresh;
};
