#ifndef PEWIKU_TESTS_GOLDEN_H
#define PEWIKU_TESTS_GOLDEN_H

#include <string>

bool readFile(const std::string& path, std::string& bytes);

// Checks the text against data/golden/<name>.txt. If they differ, the text is written to <name>.actual.txt.
bool checkGolden(const std::string& name, const std::string& actual);

#endif
