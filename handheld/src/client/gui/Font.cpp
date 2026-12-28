#include "Font.h"
#include "../Options.h"
#include "../renderer/Textures.h"
#include "../renderer/Tesselator.h"
#include "../../AppPlatform.h"
#include <cmath>
#include <cstdio>
#include <memory>

namespace {
int formatColor(int index) {
    int bright = (index & 8) ? 85 : 0;
    int red = bright + ((index & 4) ? 170 : 0) + (index == 6 ? 85 : 0);
    int green = bright + ((index & 2) ? 170 : 0);
    int blue = bright + ((index & 1) ? 170 : 0);
    return (red << 16) | (green << 8) | blue;
}

void emitGlyph(Tesselator& t, FontGlyphs::Glyph g, int rows, float x, float y, bool italic) {
    // GlyphQuad::append floors the local origin before applying the text transform.
    const float left = std::floor(x - g.bearing);
    const float skew = italic ? 1.f : 0.f;
    const float u = (g.cell & 15) / 16.f;
    const float v = (g.cell >> 4) / float(rows);
    const float spanU = 0.9975f / 16.f;
    const float spanV = 0.9975f / rows;
    t.vertexUV(left - skew, y + 8, 0, u, v + spanV);
    t.vertexUV(left + 8 - skew, y + 8, 0, u + spanU, v + spanV);
    t.vertexUV(left + 8 + skew, y, 0, u + spanU, v);
    t.vertexUV(left + skew, y, 0, u, v);
}
} // namespace

Font::Font(Options* options, const std::string& name, Textures* textures, AppPlatform* platform)
    : fontName(name), _textures(textures), options(options) {
    if (platform) {
        BinaryBlob sizes = platform->readAssetFile("images/font/glyph_sizes.bin");
        std::unique_ptr<unsigned char[]> owner(sizes.data);
        if (sizes.data && sizes.size == 65536) glyphs.loadUnicode(sizes.data);
    }
    init(options);
}

void Font::onGraphicsReset() {
    init(options);
}

void Font::init(Options* currentOptions) {
    options = currentOptions;
    fontTexture = _textures->loadTexture(fontName);
    const TextureData* tex = _textures->getTemporaryTextureData(fontTexture);
    if (!tex || !tex->data || tex->w < 128 || tex->h < 128) return;

    atlasRows = tex->h / 8;
    for (int i = 0; i < FontGlyphs::CELLS && i / 16 < atlasRows; ++i) {
        int right = -1;
        for (int y = 0; y < 8; ++y) {
            int row = (i / 16 * 8 + y) * tex->w + i % 16 * 8;
            for (int x = right + 1; x < 8; ++x)
                if (tex->data[(row + x) * 4]) right = x;
        }
        glyphs.setWidth(i, i == ' ' ? 4 : right + 2);
    }
}

void Font::drawShadow(const std::string& str, float x, float y, int color) {
    draw(str, x + 1, y + 1, color, true);
    draw(str, x, y, color);
}

void Font::drawShadow(const char* str, float x, float y, int color) {
    if (str) drawShadow(std::string(str), x, y, color);
}

void Font::drawTransformed(
    const std::string& str, float x, float y, int color, float angle, float scale, bool centered, float maxWidth
) {
    float lineWidth = (float)width(str);
    if (lineWidth > maxWidth) scale *= maxWidth / lineWidth;
    glPushMatrix2();
    glTranslatef2(x, y, 0.f);
    glScalef2(scale, scale, 1.f);
    glRotatef2(angle, 0.f, 0.f, 1.f);
    if (centered) glTranslatef2(-lineWidth / 2, 0.f, 0.f);
    drawShadow(str, 0, 0, color);
    glPopMatrix2();
}

void Font::draw(const char* str, float x, float y, int color) {
    draw(str, x, y, color, false);
}

void Font::draw(const std::string& str, float x, float y, int color) {
    draw(str, x, y, color, false);
}

void Font::draw(const char* str, float x, float y, int color, bool darken) {
    if (str) draw(std::string(str), x, y, color, darken);
}

void Font::draw(const std::string& str, float x, float y, int color, bool darken) {
    Tesselator& t = Tesselator::instance;
    int page = -2;
    bool drawing = false;
    int alpha = (unsigned int)color >> 24;
    if (!alpha) alpha = 255;

    t.addOffset(x, y, 0);
    glyphs.layout(str, true, [&](FontGlyphs::Glyph g, FontGlyphs::Style style, int pen, int line) {
        if (page != g.page) {
            if (drawing) t.draw();
            page = g.page;
            char path[40];
            if (page >= 0) std::snprintf(path, sizeof(path), "font/glyph_%02X.png", page);
            TextureId id = _textures->loadAndBindTexture(page < 0 ? fontName : std::string(path));
            drawing = Textures::isTextureIdValid(id);
            if (drawing) t.begin();
        }
        if (!drawing) return;
        int rgb = style.color < 0 ? color : formatColor(style.color);
        if (darken) rgb = (rgb & 0xfcfcfc) >> 2;
        t.color((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, alpha);
        const int rows = page < 0 ? atlasRows : 16;
        emitGlyph(t, g, rows, float(pen), float(line * lineHeight), style.italic);
        if (style.bold) emitGlyph(t, g, rows, pen + (page < 0 ? 1.f : 0.5f), float(line * lineHeight), style.italic);
    });
    if (drawing) t.draw();
    t.addOffset(-x, -y, 0);
}

int Font::width(const std::string& str) {
    return glyphs.width(str);
}

int Font::advance(const std::string& str) {
    return glyphs.layout(str, true, [](FontGlyphs::Glyph, FontGlyphs::Style, int, int) {});
}

int Font::height(const std::string& str) {
    int h = 0;
    bool hasLine = false;
    for (char ch : str) {
        if (ch == '\n')
            hasLine = true;
        else {
            if (hasLine) h += lineHeight;
            hasLine = false;
        }
    }
    return h;
}

std::string Font::sanitize(const std::string& str) {
    std::string result;
    for (size_t pos = 0; pos < str.size();) {
        size_t start = pos;
        if (FontGlyphs::next(str, pos) == 0xa7) {
            if (pos < str.size()) FontGlyphs::next(str, pos);
        } else
            result.append(str, start, pos - start);
    }
    return result;
}

std::vector<std::string> Font::wrapWords(const std::string& str, float w) {
    return glyphs.wrap(str, int(w));
}

std::vector<std::string> Font::wrapWords(const std::string& str, float w, int maxLines) {
    return glyphs.wrap(str, int(w), maxLines);
}

std::string Font::cutToWidth(const std::string& str, float w) {
    return glyphs.cut(str, int(w));
}

void Font::drawWordWrap(const std::string& str, float x, float y, float w, int col) {
    for (const std::string& line : wrapWords(str, w)) {
        drawShadow(line, x, y, col);
        y += lineHeight;
    }
}
