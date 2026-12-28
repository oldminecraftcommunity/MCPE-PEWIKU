#pragma once

#include <string>
#include <vector>

#include "../../util/ListFile.h"

// operators.txt: the nicks that may change the world and its players, one on each line. Whoever enters with such
// a nick has to know the password of operators
class OperatorList
{
public:
    explicit OperatorList(const std::string& folder);

    /// False when the file is the same as it was
    bool reload();
    void add(const std::string& name);
    void remove(const std::string& name);
    bool has(const std::string& name) const;
    bool isEmpty() const { return names.empty(); }
    const std::vector<std::string>& getNames() const { return names; }

private:
    ListFile file;
    std::vector<std::string> names;
};
