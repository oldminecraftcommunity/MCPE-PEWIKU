#include "OperatorList.h"

#include <algorithm>
#include <optional>
#include <utility>

#include "../../util/StringUtils.h"

OperatorList::OperatorList(const std::string& folder) : file(folder.empty() ? "" : folder + "/operators.txt") {
    reload();
}

bool OperatorList::reload() {
    std::optional<std::vector<std::string>> lines = file.readChanged();
    if (lines) names = std::move(*lines);
    return lines.has_value();
}

void OperatorList::add(const std::string& name) {
    reload();
    if (has(name)) return;
    names.push_back(name);
    file.write(names);
}

void OperatorList::remove(const std::string& name) {
    reload();
    const std::string folded = Util::foldCase(name);
    std::erase_if(names, [&](const std::string& other) { return Util::foldCase(other) == folded; });
    file.write(names);
}

bool OperatorList::has(const std::string& name) const {
    const std::string folded = Util::foldCase(name);
    return std::any_of(names.begin(), names.end(), [&](const std::string& other) {
        return Util::foldCase(other) == folded;
    });
}
