#include "LightColors.h"

#include "../../util/Mth.h"

static float brightnessOfLevel(int level) {
    const float light = level / 15.0f;
    return light / ((1 - light) * 3 + 1);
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

// As in MCPE 0.11: a blue night, warm torches, a share of the sunrise in the light of the sky
bool LightColors::calculate(float timeOfDay, const float* sunrise, float gamma) {
    const float dark = Mth::clamp(0.8f - 2 * Mth::cos(timeOfDay * Mth::PI * 2), 0.0f, 1.0f);
    const float day = 0.2f + 0.8f * (1 - dark);
    const float sunriseShare = sunrise ? sunrise[3] * 0.3f : 0;
    const float nightTint = day * 0.65f + 0.35f;

    float skyColor[3];
    for (int i = 0; i < 3; ++i) {
        skyColor[i] = (day * 0.95f + 0.05f) * (1 - sunriseShare);
        if (sunrise) skyColor[i] += sunrise[i] * sunriseShare;
        if (i < 2) skyColor[i] *= nightTint;
    }

    // The sky keeps its color for most of the day and of the night
    if (lastGamma == gamma && lastSky[0] == skyColor[0] && lastSky[1] == skyColor[1] && lastSky[2] == skyColor[2])
        return false;
    lastGamma = gamma;
    for (int i = 0; i < 3; ++i)
        lastSky[i] = skyColor[i];

    for (int skyLevel = 0; skyLevel < Levels; ++skyLevel) {
        const float sky = brightnessOfLevel(skyLevel);
        for (int blockLevel = 0; blockLevel < Levels; ++blockLevel) {
            const float block = brightnessOfLevel(blockLevel) * 1.6f;
            float color[3] = {
                sky * skyColor[0] + block, sky * skyColor[1] + block * ((block * 0.6f + 0.4f) * 0.6f + 0.4f),
                sky * skyColor[2] + block * (block * block * 0.6f + 0.4f)
            };
            for (float& c : color) {
                c = Mth::Min(c * 0.96f + 0.03f, 1.0f);
                const float rest = 1 - c;
                c += gamma * (1 - rest * rest * rest * rest - c);
                c = c * 0.96f + 0.03f;
            }
            colors[skyLevel][blockLevel] = {color[0], color[1], color[2]};
        }
    }
    return true;
}
