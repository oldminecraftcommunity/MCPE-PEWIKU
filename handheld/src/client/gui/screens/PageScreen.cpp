#include "PageScreen.h"
#include "../components/TextBox.h"
#include "../../Minecraft.h"
#include <algorithm>

PageScreen::PageScreen(const std::string& titleId, const PageLayout::Margins& margins)
    : MenuScreen(titleId), margins(margins) {}

void PageScreen::open(std::shared_ptr<Page> page) {
    page->rows.onFold = [this] { pageChanged(); };
    pages.push_back(std::move(page));
    showPage();
}

void PageScreen::replace(std::shared_ptr<Page> page) {
    blurTextBox();
    closed.insert(closed.end(), pages.begin(), pages.end());
    pages.clear();
    open(std::move(page));
}

void PageScreen::goBack() {
    if (pages.size() <= 1) {
        close();
        return;
    }
    closed.push_back(std::move(pages.back()));
    pages.pop_back();
    showPage();
}

void PageScreen::showPage() {
    blurTextBox();
    const bool isWalking = isReachedByKeys();
    pageChanged();
    tabIndex = 0;
    if (getPage().startsAtAction && getPage().action)
        tabIndex = int(std::find(tabOrder.begin(), tabOrder.end(), getPage().action.get()) - tabOrder.begin());
    if (isWalking) selectFirstControl();
}

void PageScreen::pageChanged() {
    Page& page = getPage();
    const GuiControl* current = tabIndex < (int)tabOrder.size() ? tabOrder[tabIndex] : nullptr;
    list = &page.rows;
    header.setTitle(page.titleId);
    header.setNote(page.note, page.isReadOnly);

    header.right.clear();
    buttons.clear();
    tabOrder.clear();
    if (GuiElement* column = getColumn()) buttons.push_back(column);
    buttons.push_back(&back);
    page.rows.collectControls(tabOrder);
    if (page.action) {
        header.right.push_back(page.action.get());
        buttons.push_back(page.action.get());
        tabOrder.push_back(page.action.get());
    }
    tabOrder.push_back(&back);
    // The rows above the current one can come and go
    const auto it = std::find(tabOrder.begin(), tabOrder.end(), current);
    if (it != tabOrder.end()) tabIndex = (int)(it - tabOrder.begin());
    tabIndex = (std::min)(tabIndex, (int)tabOrder.size() - 1);
    setupPositions();
}

PageLayout::Layout PageScreen::getLayout() const {
    return PageLayout::calculate(width, height, const_cast<PageScreen*>(this)->getColumn() != nullptr, margins);
}

void PageScreen::setupPositions() {
    if (pages.empty()) return;
    MenuScreen::setupPositions();
    const auto layout = getLayout();
    if (GuiElement* column = getColumn()) {
        column->setArea(layout.column);
        column->setupPositions();
    }
    if (const TextBox* box = getBoxOverKeyboard())
        getPage().rows.placeForTyping(layout, height / 2, *box);
    else
        getPage().rows.place(layout);
}

void PageScreen::tick() {
    closed.clear();
    if (!hasPress()) getPage().tick();
    MenuScreen::tick();
}
