#include "WaterSideTexture.h"

#include "../../../world/level/tile/Tile.h"
#include "../../../util/Mth.h"

//
// WaterSideTexture
//
WaterSideTexture::WaterSideTexture() : super(Tile::water->tex + 1), _tick(0), _frame(0), _tickCount(0) {
    replicate = 2;

    current = new float[16 * 16];
    next = new float[16 * 16];
    heat = new float[16 * 16];
    heata = new float[16 * 16];

    for (int i = 0; i < 256; ++i) {
        current[i] = 0;
        next[i] = 0;
        heat[i] = 0;
        heata[i] = 0;
    }
}

WaterSideTexture::~WaterSideTexture() {
    delete[] current;
    delete[] next;
    delete[] heat;
    delete[] heata;
}

void WaterSideTexture::tick() {
    ++_tickCount;
    for (int x = 0; x < 16; x++)
        for (int y = 0; y < 16; y++) {
            float pow = 0;
            for (int xx = y - 2; xx <= y; xx++) {
                int xi = (x) & 15;
                int yi = (xx) & 15;
                pow += current[xi + yi * 16];
            }
            next[x + y * 16] = pow / 3.2f + heat[x + y * 16] * 0.8f;
        }

    for (int x = 0; x < 16; x++)
        for (int y = 0; y < 16; y++) {
            heat[x + y * 16] += heata[x + y * 16] * 0.05f;

            if (heat[x + y * 16] < 0) heat[x + y * 16] = 0;
            heata[x + y * 16] -= 0.3f;
            if (Mth::random() < 0.2) {
                heata[x + y * 16] = 0.5f;
            }
        }
    float* tmp = next;
    next = current;
    current = tmp;

    for (int i = 0; i < 256; i++) {
        float pow = current[(i - _tickCount * 16) & 255];
        if (pow > 1) pow = 1;
        if (pow < 0) pow = 0;

        float pp = pow * pow;

        // Grey: the colour is that of the depth, see SurfacePainter
        int r = (int)(214 + pp * 41);
        int g = r;
        int b = r;
        int a = 255;

        //if (anaglyph3d) {
        //  int rr = (r * 30 + g * 59 + b * 11) / 100;
        //  int gg = (r * 30 + g * 70) / (100);
        //  int bb = (r * 30 + b * 70) / (100);

        //  r = rr;
        //  g = gg;
        //  b = bb;
        //}

        pixels[i * 4 + 0] = static_cast<unsigned char>(r);
        pixels[i * 4 + 1] = static_cast<unsigned char>(g);
        pixels[i * 4 + 2] = static_cast<unsigned char>(b);
        pixels[i * 4 + 3] = static_cast<unsigned char>(a);
    }
}
