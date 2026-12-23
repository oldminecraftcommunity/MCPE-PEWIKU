#pragma once

#include <array>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include "../../util/StringUtils.h"

// The original font chooses a single alphabet for an entire string. Even ASCII
// comes from glyph_00 when one character needs a Unicode page (0x1882f4).
class FontGlyphs
{
public:
    struct Style {
        int color = -1;
        bool bold = false;
        bool italic = false;
    };

    struct Glyph {
        int page; // -1 is default8, 0..255 are Unicode pages
        int cell;
        float bearing;
        float advance;
    };

    // default8.png has 16 cells in a row. The upper 256 are the 0.11 ones, the
    // lower 256 are U+0400..U+04FF in order; a texture may lack the lower half.
    static constexpr int CELLS = 512;

    // An empty cell is 1 wide
    void setWidth(int cell, int width) { widths[cell] = width; }

    void loadUnicode(const unsigned char* sizes) { unicode.assign(sizes, sizes + 65536); }

    // Pewiku used single-byte section signs and 0xff for copyright before
    // UTF-8 support.
    static int next(const std::string& text, size_t& pos) {
        const unsigned char first = text[pos];
        if (first >= 128 && first != 0xff && first != 0xa7) return Util::utf8Next(text, pos);
        ++pos;
        return first == 0xff ? 0xa9 : first;
    }

    bool wide(const std::string& text) const {
        if (unicode.empty()) return false;
        for (size_t pos = 0; pos < text.size();) {
            int code = next(text, pos);
            if (atlasCell(code) < 0) return true;
        }
        return false;
    }

    Glyph glyph(int code, bool useUnicode) const {
        if (code < 0 || code > 65535) code = 0xfffd;
        if (isSpace(code)) return {-1, ' ', 0, 4};
        if (!useUnicode || unicode.empty()) {
            int cell = atlasCell(code);
            if (cell < 0) cell = '?';
            return {-1, cell, 0, float(widths[cell])};
        }
        unsigned char packed = unicode[code];
        int first = packed >> 4, end = (packed & 15) + 1;
        if (!packed || end <= first) return {-1, 0, 0, 0};
        return {code >> 8, code & 255, first * 0.5f, (end - first) * 0.5f + 1};
    }

    // getLineLength (0x1883e4) truncates half-width advances, whereas
    // _makeTextObject (0x19282a) rounds the pen after each rendered character.
    template <class Emit> int layout(const std::string& text, bool drawing, Emit emit) const {
        bool useUnicode = wide(text);
        int x = 0, line = 0, longest = 0;
        Style style;
        for (size_t pos = 0; pos < text.size();) {
            int code = next(text, pos);
            if (code == 0xa7 && pos < text.size()) {
                int command = next(text, pos);
                if (command >= '0' && command <= '9')
                    style.color = command - '0';
                else if (command >= 'a' && command <= 'f')
                    style.color = command - 'a' + 10;
                else if (command == 'r')
                    style = Style{};
                else if (command == 'l')
                    style.bold = true;
                else if (command == 'o')
                    style.italic = true;
                continue;
            }
            if (code == '\n') {
                if (x > longest) longest = x;
                x = 0;
                ++line;
                continue;
            }
            if (drawing) {
                Glyph g = glyph(code, useUnicode);
                if (g.advance <= 0) continue;
                if (g.page >= 0 || g.cell != ' ') emit(g, style, x, line);
                x += int(g.advance + (style.bold ? (useUnicode ? 0.5f : 1.f) : 0.f) + 0.5f);
            } else {
                // getCharWidth (0x188394) indexes by codepoint before the
                // atlas remapping used exclusively for drawing (0x19276e).
                int advance;
                if (code == 0xa7) continue;
                if (isSpace(code))
                    advance = 4;
                else if (!unicode.empty() && !useUnicode && code <= 255)
                    advance = widths[code];
                else
                    advance = int(glyph(code, useUnicode || (code > 255 && !isCyrillic(code))).advance);
                if (advance > 0) x += advance + int(style.bold);
            }
        }
        return x > longest ? x : longest;
    }

    int width(const std::string& text) const {
        return layout(text, false, [](Glyph, Style, int, int) {});
    }

    // The lines of a text, none wider than maxWidth. Only a word that does not
    // fit into a line is broken, so this also works without spaces.
    std::vector<std::string> wrap(const std::string& text, int maxWidth) const {
        std::vector<std::string> lines;
        std::istringstream input(text);
        for (std::string word; input >> word;) {
            if (!lines.empty() && width(lines.back() + ' ' + word) <= maxWidth) {
                lines.back() += ' ' + word;
                continue;
            }
            while (width(word) > maxWidth) {
                size_t length = fittingLength(word, maxWidth);
                if (!length) next(word, length);
                lines.push_back(word.substr(0, length));
                word.erase(0, length);
            }
            if (!word.empty()) lines.push_back(word);
        }
        return lines;
    }

    // The same, with dots in place of the words after the last line
    std::vector<std::string> wrap(const std::string& text, int maxWidth, int maxLines) const {
        std::vector<std::string> lines = wrap(text, maxWidth);
        if ((int)lines.size() <= maxLines) return lines;
        lines.resize(maxLines > 0 ? maxLines : 0);
        if (lines.empty()) return lines;

        std::string& last = lines.back();
        while (width(last + dots()) > maxWidth && last.find(' ') != std::string::npos)
            last.erase(last.rfind(' '));
        last = endWithDots(last, maxWidth);
        return lines;
    }

    // The text with dots in place of the end that does not fit
    std::string cut(const std::string& text, int maxWidth) const {
        return width(text) <= maxWidth ? text : endWithDots(text, maxWidth);
    }

private:
    static const char* dots() { return "..."; }
    std::string endWithDots(const std::string& text, int maxWidth) const {
        return text.substr(0, fittingLength(text, maxWidth - width(dots()))) + dots();
    }

    static bool isSpace(int code) { return code == ' ' || code == 0xa0; }
    static bool isCyrillic(int code) { return code >= 0x400 && code <= 0x4ff; }

    // -1 when default8.png lacks the character
    int atlasCell(int code) const {
        if (isSpace(code)) return ' ';
        if (code < 128) return code;
        if (isCyrillic(code)) {
            const int cell = 256 + code - 0x400;
            return widths[cell] > 1 ? cell : -1;
        }
        const auto it = default8().find(code);
        return it != default8().end() ? it->second : -1;
    }

    // In bytes, always whole characters
    size_t fittingLength(const std::string& text, int maxWidth) const {
        size_t length = 0;
        for (size_t end = 0; end < text.size(); length = end) {
            next(text, end);
            if (width(text.substr(0, end)) > maxWidth) break;
        }
        return length;
    }

    // Codepoint -> cell of default8.png.
    static const std::unordered_map<int, int>& default8() {
        static const std::unordered_map<int, int> cells = [] {
            // clang-format off
            static constexpr unsigned short codes[256] = {
                0x00c0, 0x00c1, 0x00c2, 0x00c8, 0x00ca, 0x00cb, 0x00cd, 0x00d3,
                0x00d4, 0x00d5, 0x00da, 0x00df, 0x00e3, 0x00f5, 0x011f, 0x0130,
                0x0131, 0x0152, 0x0153, 0x015e, 0x015f, 0x0174, 0x0175, 0x017e,
                0x0207, 0x00a7, 0x00a9, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
                0x0020, 0x0021, 0x0022, 0x0023, 0x0024, 0x0025, 0x0026, 0x0027,
                0x0028, 0x0029, 0x002a, 0x002b, 0x002c, 0x002d, 0x002e, 0x002f,
                0x0030, 0x0031, 0x0032, 0x0033, 0x0034, 0x0035, 0x0036, 0x0037,
                0x0038, 0x0039, 0x003a, 0x003b, 0x003c, 0x003d, 0x003e, 0x003f,
                0x0040, 0x0041, 0x0042, 0x0043, 0x0044, 0x0045, 0x0046, 0x0047,
                0x0048, 0x0049, 0x004a, 0x004b, 0x004c, 0x004d, 0x004e, 0x004f,
                0x0050, 0x0051, 0x0052, 0x0053, 0x0054, 0x0055, 0x0056, 0x0057,
                0x0058, 0x0059, 0x005a, 0x005b, 0x005c, 0x005d, 0x005e, 0x005f,
                0x0060, 0x0061, 0x0062, 0x0063, 0x0064, 0x0065, 0x0066, 0x0067,
                0x0068, 0x0069, 0x006a, 0x006b, 0x006c, 0x006d, 0x006e, 0x006f,
                0x0070, 0x0071, 0x0072, 0x0073, 0x0074, 0x0075, 0x0076, 0x0077,
                0x0078, 0x0079, 0x007a, 0x007b, 0x007c, 0x007d, 0x007e, 0x0000,
                0x00c7, 0x00fc, 0x00e9, 0x00e2, 0x00e4, 0x00e0, 0x00e5, 0x00e7,
                0x00ea, 0x00eb, 0x00e8, 0x00ef, 0x00ee, 0x00ec, 0x00c4, 0x00c5,
                0x00c9, 0x00e6, 0x00c6, 0x00f4, 0x00f6, 0x00f2, 0x00fb, 0x00f9,
                0x00ff, 0x00d6, 0x00dc, 0x00f8, 0x00a3, 0x00d8, 0x00d7, 0x0192,
                0x00e1, 0x00ed, 0x00f3, 0x00fa, 0x00f1, 0x00d1, 0x00aa, 0x00ba,
                0x00bf, 0x00ae, 0x00ac, 0x00bd, 0x00bc, 0x00a1, 0x00ab, 0x00bb,
                0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556,
                0x2555, 0x2563, 0x2551, 0x2557, 0x255d, 0x255c, 0x255b, 0x2510,
                0x2514, 0x2534, 0x252c, 0x251c, 0x2500, 0x253c, 0x255e, 0x255f,
                0x255a, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256c, 0x2567,
                0x2568, 0x2564, 0x2565, 0x2559, 0x2558, 0x2552, 0x2553, 0x256b,
                0x256a, 0x2518, 0x250c, 0x2588, 0x2584, 0x258c, 0x2590, 0x2580,
                0x03b1, 0x03b2, 0x0393, 0x03c0, 0x03a3, 0x03c3, 0x03bc, 0x03c4,
                0x03a6, 0x0398, 0x03a9, 0x03b4, 0x221e, 0x2205, 0x2208, 0x2229,
                0x2261, 0x00b1, 0x2265, 0x2264, 0x2320, 0x2321, 0x00f7, 0x2248,
                0x00b0, 0x2219, 0x00b7, 0x221a, 0x207f, 0x00b2, 0x25a0, 0x0000,
            };
            // clang-format on
            std::unordered_map<int, int> result;
            for (int i = 0; i < 256; ++i)
                if (codes[i]) result.emplace(codes[i], i);
            return result;
        }();
        return cells;
    }

    std::array<int, CELLS> widths{};
    std::vector<unsigned char> unicode;
};
