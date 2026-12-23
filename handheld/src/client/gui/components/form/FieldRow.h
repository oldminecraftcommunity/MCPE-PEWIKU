#pragma once

#include "../GuiControl.h"
#include "../GuiElementContainer.h"
#include <string>
#include <vector>

class Font;

// A row of a form: a label, the controls under it, which share the width, and sometimes a note
class FieldRow : public GuiElementContainer
{
public:
    FieldRow(Font& font, const std::string& label);

    template <class Field> Field& add(Field* control) {
        controls.push_back(control);
        return addChild(control);
    }
    // Call setupPositions of the list after that
    void setNote(const std::string& text) { note = text; }
    const std::vector<GuiControl*>& getControls() const { return controls; }

    void setupPositions() override;
    void render(Minecraft* minecraft, int xm, int ym) override;

private:
    Font& font;
    const std::string label;
    std::string note;
    std::vector<std::string> noteLines;
    std::vector<GuiControl*> controls;
};
