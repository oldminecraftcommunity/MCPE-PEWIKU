#pragma once

#include "../components/PageList.h"
#include "../components/buttons/HeaderButton.h"
#include <memory>
#include <string>

class CaptionedRow;
class Font;
class Minecraft;
class PageScreen;
class TextField;

// What a PageScreen shows under its header, and what stands in the header meanwhile
class Page
{
public:
    Page(PageScreen& screen, const std::string& titleId);
    virtual ~Page();

    // The rows are made anew only here: a row that is pressed must not go away under its own click. Call
    // PageScreen::pageChanged() after that
    virtual void tick() {}

    /// @return The row under the name of the field. The keys walk over the rows in their order
    CaptionedRow& addField(const std::string& captionId, TextField* field, const std::string& hintId = "");
    void addSpace(int height);
    /// The main button of the page, at the right end of the header
    HeaderButton& setAction(HeaderButton* button);

    PageScreen& screen;
    const std::string titleId;
    PageList rows;
    // A quiet text in the place of the button, with a padlock when nothing can be changed here
    std::string note;
    bool isReadOnly = false;
    std::unique_ptr<HeaderButton> action;
    // The keys start there, so that Enter is enough for a form that is fine as it is
    bool startsAtAction = false;

protected:
    Minecraft& minecraft;
    Font& font;
};
