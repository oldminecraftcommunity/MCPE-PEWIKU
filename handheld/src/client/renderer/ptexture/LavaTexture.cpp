#include "LavaTexture.h"

#include "../../../world/level/tile/Tile.h"
#include "../../../util/Mth.h"

LavaTexture::LavaTexture() : LavaTexture(Tile::lava->tex) {}

LavaTexture::LavaTexture(int tex)
    : super(tex),
      current(new float[16 * 16]()),
      next(new float[16 * 16]()),
      heat(new float[16 * 16]()),
      heata(new float[16 * 16]()) {}

LavaTexture::~LavaTexture() {
    delete[] current;
    delete[] next;
    delete[] heat;
    delete[] heata;
}

void LavaTexture::tick() {
    step();
    draw(0);
}

void LavaTexture::step() {
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            const int xxo = (int)(Mth::sin(y * Mth::PI * 2 / 16) * 1.2f);
            const int yyo = (int)(Mth::sin(x * Mth::PI * 2 / 16) * 1.2f);
            float pow = 0;
            for (int xx = x - 1; xx <= x + 1; xx++)
                for (int yy = y - 1; yy <= y + 1; yy++) {
                    pow += current[((xx + xxo) & 15) + ((yy + yyo) & 15) * 16];
                }
            const int i = x + y * 16;
            next[i] = pow * 0.1f + (heat[x + y * 16] + heat[((x + 1) & 15) + y * 16] +
                                    heat[((x + 1) & 15) + ((y + 1) & 15) * 16] + heat[x + ((y + 1) & 15) * 16]) *
                                       0.2f;

            heat[i] += heata[i] * 0.01f;
            if (heat[i] < 0) heat[i] = 0;
            heata[i] -= 0.06f;
            if (Mth::random() < 0.005f) heata[i] = 1.5f;
        }

    float* tmp = next;
    next = current;
    current = tmp;
}

void LavaTexture::draw(int rowShift) {
    for (int i = 0; i < 256; i++) {
        float pow = current[(i - rowShift * 16) & 255] * 2;
        if (pow > 1) pow = 1;
        if (pow < 0) pow = 0;

        pixels[i * 4 + 0] = (unsigned char)(pow * 100 + 155);
        pixels[i * 4 + 1] = (unsigned char)(pow * pow * 255);
        pixels[i * 4 + 2] = (unsigned char)(pow * pow * pow * pow * 128);
        pixels[i * 4 + 3] = 255;
    }
}
