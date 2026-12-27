#include "ResetText.h"
#include "../../../../locale/I18n.h"
#include <algorithm>

std::string ResetText::describe(const std::vector<std::string>& names) {
    constexpr size_t Longest = 3; // names in the list
    const size_t shown = (std::min)(names.size(), Longest);
    std::string list;
    for (size_t i = 0; i < shown; ++i)
        list += (i > 0 ? ", " : "") + names[i];
    if (names.size() > shown) list += ", " + I18n::format("options.reset.more", {std::to_string(names.size() - shown)});
    return I18n::format("options.reset.changes", {list});
}
