#include "SkyColors.h"

#include <array>
#include <cmath>

#include "../../../util/Mth.h"

static Vec3 rgb(int color) {
    return Vec3((color >> 16 & 0xff) / 255.0f, (color >> 8 & 0xff) / 255.0f, (color & 0xff) / 255.0f);
}

namespace {
struct SkyMoment {
    float sunHeight; // the sine of its angle over the horizon
    SkyColors::Palette colors;
};
} // namespace

// From day to night. Mornings are the same the other way round.
static const std::array<SkyMoment, 6>& getMoments() {
    // clang-format off
    static const std::array<SkyMoment, 6> moments = {{
        //        zenith         haze           sunHaze        band           sunBand        cloud          sunCloud
        {0.32f,  {rgb(0x6a9ee0), rgb(0xb0d2fc), rgb(0xb0d2fc), rgb(0x8cb8ee), rgb(0x8cb8ee), rgb(0xffffff), rgb(0xffffff), 0, 1}},
        {0.14f,  {rgb(0x5c8cd2), rgb(0xb2c2ea), rgb(0xfbd9a0), rgb(0xbcc0e6), rgb(0xf6cdb4), rgb(0xfbf0f0), rgb(0xffeed2), 0.75f, 0}},
        {0,      {rgb(0x3f5fa4), rgb(0x8785b2), rgb(0xff9a4c), rgb(0xc896b6), rgb(0xf78f82), rgb(0xdab2c2), rgb(0xffbe96), 1, 0}},
        {-0.12f, {rgb(0x1d2c60), rgb(0x3c4373), rgb(0xd85f3a), rgb(0x6a5288), rgb(0xa14c7c), rgb(0x74608c), rgb(0xe28280), 1, 0}},
        {-0.24f, {rgb(0x0b1334), rgb(0x161e42), rgb(0x4e2c4c), rgb(0x1b2148), rgb(0x332553), rgb(0x272d50), rgb(0x553c5c), 0.8f, 0}},
        {-0.36f, {rgb(0x060a1c), rgb(0x0b1124), rgb(0x0b1124), rgb(0x080d20), rgb(0x080d20), rgb(0x1a2038), rgb(0x1a2038), 0, 0}},
    }};
    // clang-format on
    return moments;
}

static SkyColors::Palette mix(const SkyColors::Palette& a, const SkyColors::Palette& b, float share) {
    return {
        a.zenith.lerp(b.zenith, share),
        a.haze.lerp(b.haze, share),
        a.sunHaze.lerp(b.sunHaze, share),
        a.band.lerp(b.band, share),
        a.sunBand.lerp(b.sunBand, share),
        a.cloud.lerp(b.cloud, share),
        a.sunCloud.lerp(b.sunCloud, share),
        Mth::lerp(a.bandShare, b.bandShare, share),
        Mth::lerp(a.skyInHaze, b.skyInHaze, share)
    };
}

static SkyColors::Palette getPalette(float sunHeight) {
    const auto& moments = getMoments();
    if (sunHeight >= moments.front().sunHeight) return moments.front().colors;
    for (std::size_t i = 1; i < moments.size(); ++i) {
        const SkyMoment &before = moments[i - 1], &after = moments[i];
        if (sunHeight < after.sunHeight) continue;
        const float share = (before.sunHeight - sunHeight) / (before.sunHeight - after.sunHeight);
        return mix(before.colors, after.colors, share);
    }
    return moments.back().colors;
}

SkyColors::SkyColors(float timeOfDay, float skyInHaze) {
    const float sunAngle = timeOfDay * Mth::TWO_PI;
    colors = getPalette(std::cos(sunAngle));
    sunSide = std::sin(sunAngle) < 0 ? 1.0f : -1.0f;

    const float share = skyInHaze * colors.skyInHaze;
    colors.haze = colors.haze.lerp(colors.zenith, share);
    colors.sunHaze = colors.sunHaze.lerp(colors.zenith, share);
}

void SkyColors::dim(float brightness) {
    colors.haze *= brightness;
    colors.sunHaze *= brightness;
    colors.bandShare *= brightness;
}

void SkyColors::chill(float share) {
    // The colours of the sunset and of the night stay
    const float light = (colors.haze.x + colors.haze.y + colors.haze.z) / 3;
    share *= Mth::clamp((light - 0.25f) / 0.45f, 0.0f, 1.0f) * (1 - 0.8f * colors.bandShare);
    const auto makePale = [share](Vec3& color, float part) {
        const float light = (color.x + color.y + color.z) / 3;
        color = color.lerp(Vec3(light * 1.06f, light * 1.11f, light * 1.17f), part * share);
    };
    makePale(colors.haze, 0.7f);
    makePale(colors.sunHaze, 0.7f * (1 - colors.bandShare));
    makePale(colors.band, 0.5f);
    makePale(colors.zenith, 0.25f);
}

void SkyColors::evenOut() {
    colors.haze = colors.sunHaze = getHaze(0);
}

void SkyColors::toAnaglyph() {
    for (Vec3* color :
         {&colors.zenith, &colors.haze, &colors.sunHaze, &colors.band, &colors.sunBand, &colors.cloud,
          &colors.sunCloud}) {
        const float r = color->x, g = color->y, b = color->z;
        *color = Vec3((r * 30 + g * 59 + b * 11) / 100, (r * 30 + g * 70) / 100, (r * 30 + b * 70) / 100);
    }
}

float SkyColors::getGlow(float east) const {
    const float nearness = 0.5f + 0.5f * east * sunSide;
    return nearness * nearness;
}

Vec3 SkyColors::getHaze(float east) const {
    return colors.haze.lerp(colors.sunHaze, getGlow(east));
}

Vec3 SkyColors::getSky(float east, float height, float hazeShare) const {
    // With height the haze turns into the band, and the band into the colour overhead
    const float way = Mth::clamp(height / 0.24f, 0.0f, 1.0f), rest = 1 - height;
    const float bandShare = colors.bandShare * way * way * (3 - 2 * way);
    const Vec3 low = getHaze(east).lerp(colors.band.lerp(colors.sunBand, getGlow(east)), bandShare);
    const float lowShare = Mth::Min(1.6f * bandShare * rest * rest, 1.0f);
    return colors.zenith.lerp(low, 1 - (1 - hazeShare) * (1 - lowShare));
}

Vec3 SkyColors::getCloud(float east) const {
    return colors.cloud.lerp(colors.sunCloud, getGlow(east));
}

static bool isClose(const Vec3& a, const Vec3& b) {
    constexpr float Tolerance = 0.5f / 255;
    return std::abs(a.x - b.x) <= Tolerance && std::abs(a.y - b.y) <= Tolerance && std::abs(a.z - b.z) <= Tolerance;
}

bool SkyColors::looksLike(const SkyColors& other) const {
    const Palette &a = colors, &b = other.colors;
    return hasCloudsLike(other) && isClose(a.zenith, b.zenith) && isClose(a.haze, b.haze) &&
           isClose(a.sunHaze, b.sunHaze) && isClose(a.band, b.band) && isClose(a.sunBand, b.sunBand) &&
           std::abs(a.bandShare - b.bandShare) <= 0.5f / 255;
}

bool SkyColors::hasCloudsLike(const SkyColors& other) const {
    return sunSide == other.sunSide && isClose(colors.cloud, other.colors.cloud) &&
           isClose(colors.sunCloud, other.colors.sunCloud);
}
