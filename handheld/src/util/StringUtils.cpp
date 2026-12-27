#include "StringUtils.h"
#include <algorithm>
#include <charconv>
#include "../platform/log.h"

namespace Util {

/// @return true if <s> starts with <start>, false if not
bool startsWith(const std::string& s, const std::string& start) {
    return s.starts_with(start);
}

// Naive (e.g. slow and stupid) implementation. @todo: fix
/// @return A reference to s
std::string& stringReplace(std::string& s, const std::string& src, const std::string& dst, int maxCount /*= -1*/) {
    while (maxCount--) {
        std::string::size_type pos = s.find(src);
        if (pos == std::string::npos) break;
        s.replace(pos, src.length(), dst);
    }
    return s;
}

/// @return A string trimmed from white space characters on both ends
std::string stringTrim(const std::string& s) {
    return stringTrim(s, " \t\n\r", true, true);
}

/// @return A string trimmed from given characters on any end
std::string stringTrim(const std::string& s, const std::string& chars, bool left, bool right) {
    const int len = static_cast<int>(s.length());

    if (len == 0 || chars.empty() || ((left || right) == false)) return "";

    int i = 0, j = len - 1;

    if (left) {
        for (; i < len; ++i)
            if (std::find(chars.begin(), chars.end(), s[i]) == chars.end()) break;
    }
    if (right) {
        for (; j >= i; --j)
            if (std::find(chars.begin(), chars.end(), s[j]) == chars.end()) break;
    }
    return s.substr(i, j - i + 1);
}

static bool isUtf8Continuation(char c) {
    return (c & 0xc0) == 0x80;
}

std::string toLower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return s;
}

std::string foldCase(const std::string& s) {
    std::string folded;
    for (size_t pos = 0; pos < s.size();) {
        const size_t begin = pos;
        int code = utf8Next(s, pos);
        if (code < 0x400 || code > 0x42f) {
            folded += toLower(s.substr(begin, pos - begin));
            continue;
        }
        code += code < 0x410 ? 0x50 : 0x20;
        folded += static_cast<char>(0xc0 | code >> 6);
        folded += static_cast<char>(0x80 | (code & 0x3f));
    }
    return folded;
}

std::string toHex(std::span<const unsigned char> bytes) {
    std::string text;
    for (const unsigned char byte : bytes)
        for (const int digit : {byte >> 4, byte & 15})
            text += "0123456789abcdef"[digit];
    return text;
}

bool fromHex(std::string_view text, std::span<unsigned char> bytes) {
    if (text.size() != bytes.size() * 2) return false;
    for (size_t i = 0; i < bytes.size(); ++i) {
        const char* digits = text.data() + i * 2;
        if (std::from_chars(digits, digits + 2, bytes[i], 16).ptr != digits + 2) return false;
    }
    return true;
}

int utf8Length(const std::string& s) {
    return (int)std::count_if(s.begin(), s.end(), [](char c) { return !isUtf8Continuation(c); });
}

int utf8Next(const std::string& s, size_t& pos) {
    const unsigned char first = s[pos++];
    if (first < 0x80) return first;
    if (first < 0xc2 || first > 0xf4) return 0xfffd;
    const int rest = first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
    if (s.size() - pos < size_t(rest)) return 0xfffd;
    int code = first & (0x7f >> (rest + 1));
    for (int i = 0; i < rest; ++i) {
        if (!isUtf8Continuation(s[pos + i])) return 0xfffd;
        code = (code << 6) | (s[pos + i] & 0x3f);
    }
    pos += rest;
    const bool isOverlong = rest == 2 && code < 0x800;
    const bool isSurrogate = code >= 0xd800 && code <= 0xdfff;
    return rest == 3 || isOverlong || isSurrogate || code == 0xffff ? 0xfffd : code;
}

bool isTextCharacter(int code) {
    return code >= 32 && code != 127 && code != 0xa7 && code != 0xfffd;
}

std::string utf8Cut(const std::string& s, int maxLength) {
    size_t end = 0;
    for (int length = 0; end < s.size(); ++end)
        if (!isUtf8Continuation(s[end]) && length++ == maxLength) break;
    return s.substr(0, end);
}

void utf8RemoveLast(std::string& s) {
    while (!s.empty()) {
        const char last = s.back();
        s.pop_back();
        if (!isUtf8Continuation(last)) break;
    }
}

/// @return The "Java" implementation for string hash codes
int hashCode(const std::string& s) {
    int hash = 0;
    for (char c : s)
        hash = ((hash << 5) - hash) + c;
    return hash;
}

std::string format(const std::string& text, const std::vector<std::string>& args) {
    std::string result;
    size_t nextArg = 0;
    for (size_t i = 0; i < text.size();) {
        const char type = text[i] == '%' && i + 1 < text.size() ? text[i + 1] : 0;
        size_t length = 2;
        size_t arg = args.size();
        if (type >= '1' && type <= '9') {
            arg = type - '1';
            if (text.compare(i + 2, 2, "$s") == 0 || text.compare(i + 2, 2, "$d") == 0) length = 4;
        } else if (type == 's' || type == 'd') {
            arg = nextArg++;
        } else if (type == '%') {
            result += '%';
            i += 2;
            continue;
        }

        if (arg < args.size()) {
            result += args[arg];
            i += length;
        } else {
            result += text[i++];
        }
    }
    return result;
}

}; // end namespace Util
