#include "LightColors.h"

#include <cmath>

#include "sky/SkyColors.h"
#include "../../util/Mth.h"

// bend: how fast light fades from the brightest level down
static float brightnessOfLevel(int level, float bend) {
    const float light = level / 15.0f;
    return light / ((1 - light) * bend + 1);
}

// The darkest brightness takes light down towards black where it is weaker than this
constexpr float DarkReach = 0.25f;
// What a place without light has at the usual brightness. The brightest one adds Lift to it, and less to lighter
// colours up to LiftReach above it. 2 * Lift must stay below LiftReach, or more light could be darker
constexpr float Lightless = 0.03f * 0.96f + 0.03f;
constexpr float Lift = 0.17f, LiftReach = 0.36f;
// The fog of a long view loses its whiteness where the camera has less light than this
constexpr float FogReach = 0.2f;

// From -1 at the darkest brightness through 0 at the usual one to 1 at the brightest
static float getShift(int brightness) {
    return static_cast<float>(brightness - LightColors::UsualBrightness) / LightColors::UsualBrightness;
}

// 1 where there is no light, falls smoothly to 0 at the light `reach`
static float getDarkness(float light, float reach) {
    const float rest = 1 - Mth::Min(light / reach, 1.0f);
    return rest * rest;
}

float LightColors::getFogShare(int brightness, float light) {
    return 1 + Mth::Min(getShift(brightness), 0.0f) * getDarkness(light, FogReach);
}

static LightColors::Color lerp(const LightColors::Color& a, const LightColors::Color& b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

LightColors::Color LightColors::blend(float sky, float block) const {
    const int sky0 = Mth::clamp((int)sky, 0, Levels - 1), sky1 = Mth::Min(sky0 + 1, Levels - 1);
    const int block0 = Mth::clamp((int)block, 0, Levels - 1), block1 = Mth::Min(block0 + 1, Levels - 1);
    const float skyShare = Mth::clamp(sky - sky0, 0.0f, 1.0f);
    const float blockShare = Mth::clamp(block - block0, 0.0f, 1.0f);
    return lerp(
        lerp(get(sky0, block0), get(sky0, block1), blockShare), lerp(get(sky1, block0), get(sky1, block1), blockShare),
        skyShare
    );
}

// What the light of a part of the sky is multiplied by. sunHeight: the sine of the angle of the sun over the horizon
static Vec3 getPartTint(SkyPart part, float sunHeight, const SkyColors& sky) {
    if (part == SkyPart::Whole) return Vec3(1, 1, 1);
    // From the late afternoon on, until the night comes
    const float share =
        0.7f * Mth::clamp((0.6f - sunHeight) / 0.35f, 0.0f, 1.0f) * Mth::clamp((sunHeight + 0.3f) / 0.2f, 0.0f, 1.0f);
    const float sunset = Mth::clamp((0.35f - sunHeight) / 0.3f, 0.0f, 1.0f);
    const Vec3 away = Vec3(0.97f, 0.98f, 1.05f).lerp(Vec3(0.92f, 0.92f, 1.08f), sunset);
    const Vec3 toSun = Vec3(1.14f, 0.98f, 0.76f).lerp(Vec3(1.32f, 0.96f, 0.64f), sunset);
    const float east = part == SkyPart::East ? 1.0f : part == SkyPart::West ? -1.0f : 0.0f;
    return Vec3(1, 1, 1).lerp(away.lerp(toSun, sky.getGlow(east)), share);
}

// From MCPE 0.11: a blue night, warm torches, a share of the sunrise in the light of the sky. The evenings are longer
bool LightColors::calculate(float timeOfDay, const float* sunrise, int newBrightness, bool hasSunnySides) {
    const float sunHeight = std::cos(timeOfDay * Mth::TWO_PI);
    const float dark = Mth::clamp(0.45f - 1.55f * sunHeight, 0.0f, 1.0f);
    // The brighter settings have a lighter night. With the lift of the dark the brightest one looks like a night of 0.27
    const float night = 0.2f + 0.02f * Mth::Max(getShift(newBrightness), 0.0f);
    const float day = night + (1 - night) * (1 - dark);
    const float sunriseShare = sunrise ? sunrise[3] * 0.3f : 0;
    const float nightTint = 1 - 0.5f * Mth::clamp(-sunHeight / 0.3f, 0.0f, 1.0f);
    const SkyColors sky(timeOfDay, 0);

    // The sky keeps its color for most of the day and of the night
    bool isChanged = brightness != newBrightness;
    brightness = newBrightness;
    for (int part = 0; part < SkyParts; ++part) {
        const Vec3 tint = hasSunnySides ? getPartTint(static_cast<SkyPart>(part), sunHeight, sky) : Vec3(1, 1, 1);
        const float tints[3] = {tint.x * nightTint, tint.y * nightTint, tint.z};
        for (int i = 0; i < 3; ++i) {
            float color = (day * 0.95f + 0.05f) * (1 - sunriseShare);
            if (sunrise) color += sunrise[i] * sunriseShare;
            color *= tints[i];
            isChanged = isChanged || skyColors[part][i] != color;
            skyColors[part][i] = color;
        }
    }
    if (!isChanged) return false;
    for (int part = 0; part < SkyParts; ++part)
        calculatePart(part);
    return true;
}

void LightColors::calculatePart(int part) {
    const float* skyColor = skyColors[part];
    // Only what has little light changes: the darker settings take it down to black, the brighter ones lift it
    const float shift = getShift(brightness);
    for (int skyLevel = 0; skyLevel < Levels; ++skyLevel) {
        const float sky = brightnessOfLevel(skyLevel, 3);
        for (int blockLevel = 0; blockLevel < Levels; ++blockLevel) {
            const float block = brightnessOfLevel(blockLevel, 2) * 1.6f;
            float color[3] = {
                sky * skyColor[0] + block, sky * skyColor[1] + block * ((block * 0.6f + 0.4f) * 0.6f + 0.4f),
                sky * skyColor[2] + block * (block * block * 0.6f + 0.4f)
            };
            const float light = Mth::Max(color[0], Mth::Max(color[1], color[2]));
            const float darkening = 1 + Mth::Min(shift, 0.0f) * getDarkness(light, DarkReach);
            for (float& c : color)
                c = Mth::Min(c * 0.96f + 0.03f, 1.0f) * 0.96f + 0.03f;
            const Color usual = {color[0], color[1], color[2]};
            const float lifting = Mth::Max(shift, 0.0f) * Lift * getDarkness(usual.brightness() - Lightless, LiftReach);
            colors[part][skyLevel][blockLevel] = {
                usual.r * darkening + lifting, usual.g * darkening + lifting, usual.b * darkening + lifting
            };
        }
    }
}
