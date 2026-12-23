#include "FireTexture.h"

#include "../../../world/level/tile/FireTile.h"

FireTexture::FireTexture() : super(Tile::fire->tex), current(new float[W * H]()), next(new float[W * H]()) {}

FireTexture::~FireTexture() {
    delete[] current;
    delete[] next;
}

void FireTexture::tick() {
    for (int x = 0; x < W; x++)
        for (int y = 0; y < H; y++) {
            int count = 18;
            float pow = current[x + (y + 1) % H * W] * count;
            for (int xx = x - 1; xx <= x + 1; xx++)
                for (int yy = y; yy <= y + 1; yy++) {
                    if (xx >= 0 && yy >= 0 && xx < W && yy < H) pow += current[xx + yy * W];
                    count++;
                }
            next[x + y * W] = pow / (count * 1.05f);
            if (y >= H - 1) {
                // One draw split into bytes: about r1*r2*r3*4 + r4*0.1 + 0.2
                const unsigned int r = (unsigned int)random.genrand_int32();
                next[x + y * W] =
                    (r >> 24) / 2560.0f + 0.2f + (r & 255) * ((r >> 8) & 255) * ((r >> 16) & 255) / 4194304.0f;
            }
        }

    float* tmp = next;
    next = current;
    current = tmp;

    for (int i = 0; i < 256; i++) {
        float pow = current[i] * 1.8f;
        if (pow > 1) pow = 1;
        if (pow < 0) pow = 0;

        const float pow2 = pow * pow;
        const float pow10 = pow2 * pow2 * pow2 * pow2 * pow2;
        pixels[i * 4 + 0] = (unsigned char)(pow * 155 + 100);
        pixels[i * 4 + 1] = (unsigned char)(pow2 * 255);
        pixels[i * 4 + 2] = (unsigned char)(pow10 * 255);
        pixels[i * 4 + 3] = pow < 0.5f ? 0 : 255;
    }
}
