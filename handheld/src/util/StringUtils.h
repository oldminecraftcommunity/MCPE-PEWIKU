#ifndef STRINGUTILS_H__
#define STRINGUTILS_H__

#include <string>
#include <vector>

namespace Util {

/// @return true if <s> starts with <start>, false if not
bool startsWith(const std::string& s, const std::string& start);

/// @return A reference to s
std::string& stringReplace(std::string& s, const std::string& src, const std::string& dst, int maxCount = -1);

/// @return A string trimmed from white space characters on both ends
std::string stringTrim(const std::string& S);

/// @return A string trimmed from given characters on any end
std::string stringTrim(const std::string& S, const std::string& chars, bool left = true, bool right = true);

/// @return The text with the arguments in place of %1, %1$s, %s or %d
std::string format(const std::string& text, const std::vector<std::string>& args);

/// @return The string with lowercase Latin letters
std::string toLower(std::string s);

/// @return The number of characters in UTF-8 text
int utf8Length(const std::string& s);

/// Removes the last character of UTF-8 text
void utf8RemoveLast(std::string& s);

/// @return The "Java" implementation for string hash codes
int hashCode(const std::string& s);

}; // end namespace Util

#endif /*STRINGUTILS_H__*/
