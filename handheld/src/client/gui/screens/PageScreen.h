#pragma once

#include "MenuScreen.h"
#include "Page.h"
#include "../components/PageLayout.h"
#include <memory>
#include <vector>

// A menu of pages: the last opened one is seen, "Back" leads to the one under it and then out of the screen
class PageScreen : public MenuScreen
{
public:
    void setupPositions() override;
    void tick() override;

    // On top of the present page, which keeps its state
    void open(std::shared_ptr<Page> page);
    // The header, the order of the keys and the positions follow the page
    void pageChanged();

    Minecraft& getMinecraft() const { return *minecraft; }
    Font& getFont() const { return *font; }

protected:
    /// @param margins Next to the rows
    PageScreen(const std::string& titleId, const PageLayout::Margins& margins);

    void goBack() override;
    // Instead of all the pages
    void replace(std::shared_ptr<Page> page);
    Page& getPage() const { return *pages.back(); }
    bool hasOnePage() const { return pages.size() == 1; }

    // At the side, for a screen that has one
    virtual GuiElement* getColumn() { return nullptr; }
    PageLayout::Layout getLayout() const;

private:
    void showPage();

    const PageLayout::Margins margins;
    std::vector<std::shared_ptr<Page>> pages;
    std::vector<std::shared_ptr<Page>> closed; // until the next tick, one of them can be in the middle of a click
};
