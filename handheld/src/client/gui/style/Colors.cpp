#include "Colors.h"
#include "../../renderer/TextureData.h"
#include "../../../AppPlatform.h"
#include "../../../platform/log.h"
#include <array>
#include <string>

constexpr int SquaresInRow = 8;

using Palette = std::array<int, SquaresInRow * SquaresInRow>;

struct PaletteFile {
    const char* name;
    Palette colors = {};
};

// In the order of ColorFile
static PaletteFile palettes[] = {{"common"}, {"controls"}, {"chat"}, {"touch"}};

ColorSquare::operator int() const {
    return palettes[(int)file].colors[row * SquaresInRow + column];
}

static void readSquares(const TextureData& picture, Palette& colors) {
    constexpr int Middle = ColorSquare::Size / 2;
    for (int row = 0; row < SquaresInRow; ++row) {
        for (int column = 0; column < SquaresInRow; ++column) {
            const int x = column * ColorSquare::Size + Middle, y = row * ColorSquare::Size + Middle;
            if (x >= picture.w || y >= picture.h) continue;
            const unsigned char* pixel = picture.data + 4 * (y * picture.w + x);
            colors[row * SquaresInRow + column] = pixel[3] << 24 | pixel[0] << 16 | pixel[1] << 8 | pixel[2];
        }
    }
}

void Colors::load(AppPlatform& platform) {
    for (PaletteFile& file : palettes) {
        const std::string path = "pewiku/gui/colors/" + std::string(file.name) + ".png";
        const TextureData picture = platform.loadTexture(path, true);
        if (!picture.data) {
            LOGW("No colours in {}\n", path);
            continue;
        }
        readSquares(picture, file.colors);
        if (!picture.memoryHandledExternally) delete[] picture.data;
    }
}
