#pragma once

#include "../GuiElementContainer.h"
#include <functional>
#include <string>

class GroupTitle;

// A plate with a name that opens and closes. The rows inside are on the same plate, under a groove.
class FoldingGroup : public GuiElementContainer
{
public:
    static constexpr int TitleHeight = 22, Gap = 3; // the gap under the plate belongs to the group

    // The name of a player has its face
    explicit FoldingGroup(const std::string& name, const std::string& value = "", bool hasFace = false);

    template <class Element> Element& add(Element* row) {
        Element& added = addChild(row);
        added.visible = open;
        return added;
    }
    void setValue(const std::string& text);
    void setNameColor(int color);
    bool isOpen() const { return open; }
    void setOpen(bool isOpen);
    // For a list of options: the line joins them
    void setSideLine(bool hasLine) { hasSideLine = hasLine; }

    // After a click on the title. The list has to place its rows again: PageList::addGroup
    std::function<void()> onToggle;

    void setupPositions() override;
    void render(Minecraft* minecraft, int xm, int ym) override;

private:
    GroupTitle& title;
    bool open = false;
    bool hasSideLine = false;
};
