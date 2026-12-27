#pragma once

#include "../Page.h"
#include "../../../options/OptionsReset.h"
#include <optional>

class SectionTitle;

// A page of the settings: sections of options, sometimes with a button that returns the usual values
class OptionsPage : public Page
{
public:
    using Page::Page;
    void tick() override;

    SectionTitle& addSection(const std::string& titleId, int spaceAbove = 0);
    // Nothing for an option that this device does not have
    void add(const Options::Option& option);

protected:
    void addReset(OptionsReset::Page page, const std::string& questionId);

private:
    std::optional<OptionsReset> reset;
};
