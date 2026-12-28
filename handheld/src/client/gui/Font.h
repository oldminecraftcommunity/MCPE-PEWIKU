#pragma once

#include <string>
#include "FontGlyphs.h"
#include "../renderer/gles.h"

class AppPlatform;
class Textures;
class Options;

class Font
{
public:
    Font(Options* options, const std::string& name, Textures* textures, AppPlatform* platform = nullptr);
    void init(Options* options);
    void onGraphicsReset();

    void draw(const char* str, float x, float y, int color);
    void draw(const std::string& str, float x, float y, int color);
    void draw(const char* str, float x, float y, int color, bool darken);
    void draw(const std::string& str, float x, float y, int color, bool darken);
    void drawShadow(const std::string& str, float x, float y, int color);
    void drawShadow(const char* str, float x, float y, int color);
    void drawTransformed(
        const std::string& str, float x, float y, int color, float angle, float scale, bool centered, float maxWidth
    );
    // The lines of a text, none wider than w
    std::vector<std::string> wrapWords(const std::string& str, float w);
    // Only some of them, with dots when there is more
    std::vector<std::string> wrapWords(const std::string& str, float w, int maxLines);
    // The text with dots in place of the end that is wider than w
    std::string cutToWidth(const std::string& str, float w);
    void drawWordWrap(const std::string& str, float x, float y, float w, int col);

    int width(const std::string& str);
    // Where the next text of the line begins: a drawn letter takes its half pixel whole, width() leaves it out
    int advance(const std::string& str);
    int height(const std::string& str);
    static std::string sanitize(const std::string& str);

    int fontTexture = 0;
    static constexpr int DefaultLineHeight = 10;
    int lineHeight = DefaultLineHeight;

private:
    std::string fontName;
    Textures* _textures;
    Options* options;
    FontGlyphs glyphs;
    int atlasRows = 16;
};
