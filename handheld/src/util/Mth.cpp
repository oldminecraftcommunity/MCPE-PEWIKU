#include "Mth.h"
#include "Random.h"
#include <bit>
#include <climits>
#include <cmath>
#include <vector>

static Random _rand;

namespace Mth {
static float _sin[65536];
constexpr float _sinScale = 65536.0f / (2.0f * PI);

void initMth() {
    for (int i = 0; i < 65536; ++i)
        _sin[i] = ::sin(i / _sinScale);
}

float sqrt(float x) {
    float ret = ::sqrt(x);
    return ret;
}

// An approximation of 1 / sqrt(x) within 0.2 %
float invSqrt(float x) {
    const float half = 0.5f * x;
    x = std::bit_cast<float>(0x5f3759df - (std::bit_cast<int>(x) >> 1));
    return x * (1.5f - half * x * x);
}

// Converts like Java's (int): NaN gives 0, values outside int saturate. A plain cast of them is
// undefined behaviour.
static int toIntSaturating(float x) {
    if (std::isnan(x)) return 0;
    if (x >= 2147483648.0f) return INT_MAX;
    if (x < -2147483648.0f) return INT_MIN;
    return static_cast<int>(x);
}

int floor(float v) {
    const int i = toIntSaturating(v);
    return (v < i && i != INT_MIN) ? i - 1 : i;
}

float cos(float x) {
    //float ret = ::cos(x);
    float ret = _sin[toIntSaturating(x * _sinScale + 65536 / 4) & 65535];
    return ret;
}

float sin(float x) {
    //float ret = ::sin(x);
    float ret = _sin[toIntSaturating(x * _sinScale) & 65535];
    return ret;
}

float atan(float x) {
    float ret = ::atan(x);
    return ret;
}

float atan2(float dy, float dx) {
    float ret = ::atan2(dy, dx);
    return ret;
}

float random() {
    return _rand.nextFloat();
}
int random(int n) {
    return _rand.nextInt(n);
}

int intFloorDiv(int a, int b) {
    if (a < 0) return -((-a - 1) / b) - 1;
    return a / b;
}

float abs(float a) {
    return a >= 0 ? a : -a;
}
float Min(float a, float b) {
    return a <= b ? a : b;
}
float Max(float a, float b) {
    return a >= b ? a : b;
}

int abs(int a) {
    return a >= 0 ? a : -a;
}
int Min(int a, int b) {
    return a <= b ? a : b;
}
int Max(int a, int b) {
    return a >= b ? a : b;
}

float absDecrease(float value, float with, float min) {
    if (value > 0) return Max(min, value - with);
    return Min(value + with, -min);
}
//float absIncrease(float value, float with, float max);

int clamp(int v, int low, int high) {
    if (v > high) return high;
    return v > low ? v : low;
}
float clamp(float v, float low, float high) {
    if (v > high) return high;
    return v > low ? v : low;
}
float lerp(float src, float dst, float alpha) {
    return src + (dst - src) * alpha;
}
float smoothStep(float t) {
    t = clamp(t, 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
}
int lerp(int src, int dst, float alpha) {
    return src + (int)((dst - src) * alpha);
}

float absMax(float a, float b) {
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    return a > b ? a : b;
}

float absMaxSigned(float a, float b) {
    return abs(a) > abs(b) ? a : b;
}

float wrapDegrees(float angle) {
    angle = std::fmod(angle, 360.0f);
    if (angle >= 180) angle -= 360;
    if (angle < -180) angle += 360;
    return angle;
}

float turnTowards(float from, float to, float maxStep) {
    return from + clamp(wrapDegrees(to - from), -maxStep, maxStep);
}
}; // namespace Mth
