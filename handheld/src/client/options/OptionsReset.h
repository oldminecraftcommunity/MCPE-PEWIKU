#pragma once

#include <vector>

#include "../Options.h"

// The options of one page of the settings go back to their usual values
class OptionsReset
{
public:
    enum class Page { Graphics, Controls };

    OptionsReset(Options& options, Page page);

    /// The options that will change, in the order of the page. Those that this device does not have are left out
    std::vector<const Options::Option*> getChanges();
    void apply();

private:
    bool isUsual(const Options::Option& option);

    Options& options;
    Options usual;
    const Page page;
};
