#include "SimplexNoise.h"

#include <utility>

#include "../../../../util/Random.h"

static const signed char Gradients[12][3] = {
    {1, 1, 0},  {-1, 1, 0},  {1, -1, 0}, {-1, -1, 0}, {1, 0, 1},  {-1, 0, 1},
    {1, 0, -1}, {-1, 0, -1}, {0, 1, 1},  {0, -1, 1},  {0, 1, -1}, {0, -1, -1},
};

SimplexNoise::SimplexNoise(Random& random) {
    // 0.11 takes an offset here, but not for noise of three coordinates
    for (int i = 0; i < 3; ++i)
        random.nextFloat();

    for (int i = 0; i < 256; ++i)
        p[i] = (unsigned char)i;
    for (int i = 0; i < 256; ++i) {
        std::swap(p[i], p[i + random.nextInt(256 - i)]);
        p[i + 256] = p[i];
    }
}

static int floorOf(float value) {
    return value > 0 ? (int)value : (int)value - 1;
}

float SimplexNoise::getCorner(int gradient, float x, float y, float z) const {
    const float reach = 0.6f - x * x - y * y - z * z;
    if (reach < 0) return 0;
    const signed char* g = Gradients[gradient % 12];
    return reach * reach * reach * reach * (g[0] * x + g[1] * y + g[2] * z);
}

float SimplexNoise::getValue(float x, float y, float z) const {
    const float F3 = 1 / 3.0f, G3 = 1 / 6.0f;

    // The cell, and the place in it
    const float s = (x + y + z) * F3;
    const int i = floorOf(x + s), j = floorOf(y + s), k = floorOf(z + s);
    const float t = (i + j + k) * G3;
    const float x0 = x - (i - t), y0 = y - (j - t), z0 = z - (k - t);

    // The second and the third corner of the simplex, the others are 0 0 0 and 1 1 1
    int i1 = 0, j1 = 0, k1 = 0, i2 = 1, j2 = 1, k2 = 1;
    if (x0 >= y0) {
        if (y0 >= z0) {
            i1 = 1;
            k2 = 0;
        } else if (x0 >= z0) {
            i1 = 1;
            j2 = 0;
        } else {
            k1 = 1;
            j2 = 0;
        }
    } else {
        if (y0 < z0) {
            k1 = 1;
            i2 = 0;
        } else if (x0 < z0) {
            j1 = 1;
            i2 = 0;
        } else {
            j1 = 1;
            k2 = 0;
        }
    }

    const int ii = i & 255, jj = j & 255, kk = k & 255;
    const float sum = getCorner(p[ii + p[jj + p[kk]]], x0, y0, z0) +
                      getCorner(p[ii + i1 + p[jj + j1 + p[kk + k1]]], x0 - i1 + G3, y0 - j1 + G3, z0 - k1 + G3) +
                      getCorner(p[ii + i2 + p[jj + j2 + p[kk + k2]]], x0 - i2 + F3, y0 - j2 + F3, z0 - k2 + F3) +
                      getCorner(p[ii + 1 + p[jj + 1 + p[kk + 1]]], x0 - 0.5f, y0 - 0.5f, z0 - 0.5f);
    return 32 * sum;
}
