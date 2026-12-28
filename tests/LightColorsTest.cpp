#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>

#include "client/renderer/LightColors.h"
#include "world/level/dimension/Dimension.h"

namespace {

constexpr int Darkest = 0, Usual = LightColors::UsualBrightness, Brightest = LightColors::Brightnesses - 1;

LightColors getColors(float timeOfDay, int brightness = Usual, bool hasSunnySides = false) {
    Dimension dimension;
    LightColors colors;
    colors.calculate(timeOfDay, dimension.getSunriseColor(timeOfDay, 0), brightness, hasSunnySides);
    return colors;
}

float getDifference(const LightColors::Color& a, const LightColors::Color& b) {
    return (std::max)({std::fabs(a.r - b.r), std::fabs(a.g - b.g), std::fabs(a.b - b.b)});
}

// The largest difference between two neighbouring levels
float getLargestStep(const LightColors& colors) {
    float largest = 0;
    for (int sky = 0; sky < LightColors::Levels; ++sky)
        for (int block = 0; block < LightColors::Levels; ++block) {
            if (sky > 0)
                largest = (std::max)(largest, getDifference(colors.get(sky, block), colors.get(sky - 1, block)));
            if (block > 0)
                largest = (std::max)(largest, getDifference(colors.get(sky, block), colors.get(sky, block - 1)));
        }
    return largest;
}

// The colours of the usual brightness without a sunrise, sky: its colour at this time of day
LightColors::Color getUsualColor(int skyLevel, int blockLevel, const LightColors::Color& sky) {
    const auto ofLevel = [](int level, float bend) {
        const float light = level / 15.0f;
        return light / ((1 - light) * bend + 1);
    };
    const float skyLight = ofLevel(skyLevel, 3), block = ofLevel(blockLevel, 2) * 1.6f;
    const auto finish = [](float c) { return (std::min)(c * 0.96f + 0.03f, 1.0f) * 0.96f + 0.03f; };
    return {
        finish(skyLight * sky.r + block), finish(skyLight * sky.g + block * ((block * 0.6f + 0.4f) * 0.6f + 0.4f)),
        finish(skyLight * sky.b + block * (block * block * 0.6f + 0.4f))
    };
}

} // namespace

TEST_CASE("Only a change in skylight or brightness invalidates the light texture") {
    LightColors light;
    CHECK(light.calculate(0, nullptr, 2, true));
    CHECK_FALSE(light.calculate(0.01f, nullptr, 2, true));
    CHECK(light.calculate(0.01f, nullptr, 3, true));
    CHECK(light.calculate(0.5f, nullptr, 3, true));
    CHECK_FALSE(light.calculate(0.51f, nullptr, 3, true));
    const float dawn[] = {1, 0.7f, 0.4f, 0.5f};
    CHECK(light.calculate(0.51f, dawn, 3, true));
    CHECK_FALSE(light.calculate(0.51f, dawn, 3, true));
}

TEST_CASE("The light changes over the day without steps") {
    const int Ticks = 14400;
    float largest = 0;
    LightColors before = getColors(0, Usual, true);
    for (int tick = 1; tick <= Ticks; ++tick) {
        const LightColors now = getColors(static_cast<float>(tick) / Ticks, Usual, true);
        for (SkyPart part : {SkyPart::Whole, SkyPart::NorthSouth, SkyPart::West, SkyPart::East})
            for (int sky = 0; sky < LightColors::Levels; ++sky)
                for (int block = 0; block < LightColors::Levels; ++block)
                    largest =
                        (std::max)(largest, getDifference(before.get(sky, block, part), now.get(sky, block, part)));
        before = now;
    }
    CHECK(largest < 1 / 255.f);
}

TEST_CASE("More light is never darker") {
    for (int brightness = Darkest; brightness <= Brightest; ++brightness) {
        for (int hour = 0; hour < 24; ++hour) {
            const LightColors colors = getColors(hour / 24.f, brightness);
            bool isOrdered = true;
            for (int sky = 0; sky < LightColors::Levels; ++sky)
                for (int block = 0; block < LightColors::Levels; ++block) {
                    const float shine = colors.get(sky, block).brightness();
                    isOrdered = isOrdered && shine >= 0 && shine <= 1;
                    if (sky > 0) isOrdered = isOrdered && shine >= colors.get(sky - 1, block).brightness();
                    if (block > 0) isOrdered = isOrdered && shine >= colors.get(sky, block - 1).brightness();
                }
            CHECK(isOrdered);
        }
    }
}

TEST_CASE("The usual brightness leaves the light as it is") {
    const LightColors::Color noon = {1, 1, 1}, midnight = {0.12f, 0.12f, 0.24f};
    for (const auto& [timeOfDay, sky] : {std::pair{0.f, noon}, std::pair{0.5f, midnight}}) {
        const LightColors colors = getColors(timeOfDay);
        float largest = 0;
        for (int skyLevel = 0; skyLevel < LightColors::Levels; ++skyLevel)
            for (int block = 0; block < LightColors::Levels; ++block)
                largest = (std::max)(largest,
                                     getDifference(colors.get(skyLevel, block), getUsualColor(skyLevel, block, sky)));
        CHECK(largest < 0.00001f);
    }
}

TEST_CASE("At the darkest brightness a place without light is black") {
    const LightColors::Color black = {0, 0, 0};
    for (int hour = 0; hour < 24; ++hour)
        CHECK(getDifference(getColors(hour / 24.f, Darkest).get(0, 0), black) == 0);
    // By the moon one still sees, and a torch and the day are as they are
    CHECK(getColors(0.5f, Darkest).get(15, 0).brightness() > getColors(0.5f).get(15, 0).brightness() * 0.9f);
    CHECK(getDifference(getColors(0.5f, Darkest).get(0, 10), getColors(0.5f).get(0, 10)) == 0);
}

TEST_CASE("Each brightness is lighter in the dark and the same in full light") {
    for (float timeOfDay : {0.f, 0.23f, 0.5f}) {
        for (int brightness = Darkest + 1; brightness <= Brightest; ++brightness) {
            const LightColors lower = getColors(timeOfDay, brightness - 1), higher = getColors(timeOfDay, brightness);
            CHECK(higher.get(0, 0).brightness() > lower.get(0, 0).brightness() + 0.02f);
            bool isNeverDarker = true;
            for (int sky = 0; sky < LightColors::Levels; ++sky)
                for (int block = 0; block < LightColors::Levels; ++block)
                    isNeverDarker = isNeverDarker && higher.get(sky, block).brightness() >=
                                                         lower.get(sky, block).brightness() - 0.00001f;
            CHECK(isNeverDarker);
            CHECK(getDifference(higher.get(0, 15), lower.get(0, 15)) == 0);
            if (timeOfDay == 0) CHECK(getDifference(higher.get(15, 0), lower.get(15, 0)) == 0);
        }
    }
}

TEST_CASE("No brightness makes a step between neighbouring levels") {
    for (float timeOfDay : {0.f, 0.23f, 0.5f})
        for (int brightness = Darkest; brightness <= Brightest; ++brightness)
            CHECK(getLargestStep(getColors(timeOfDay, brightness)) <= getLargestStep(getColors(timeOfDay)) * 1.1f);
}

TEST_CASE("Only the darkest brightnesses take the whiteness from the fog of a dark place") {
    CHECK(LightColors::getFogShare(Darkest, 0) == 0);
    CHECK(LightColors::getFogShare(Darkest + 1, 0) == doctest::Approx(0.5f));
    CHECK(LightColors::getFogShare(Darkest, 0.5f) == 1);
    CHECK(LightColors::getFogShare(Darkest, 0.1f) > 0);
    CHECK(LightColors::getFogShare(Darkest, 0.1f) < 1);
    for (int brightness = Usual; brightness <= Brightest; ++brightness)
        CHECK(LightColors::getFogShare(brightness, 0) == 1);
}

TEST_CASE("Nights are blue, torches are warm, and the brightest setting lifts the night") {
    const LightColors day = getColors(0), night = getColors(0.5f), brightNight = getColors(0.5f, Brightest);
    CHECK(day.get(15, 0).brightness() > 0.95f);
    CHECK(night.get(15, 0).b > night.get(15, 0).r);
    CHECK(night.get(0, 8).r > night.get(0, 8).b);
    // The time of day means nothing where the sky does not shine
    CHECK(getDifference(day.get(0, 8), night.get(0, 8)) == 0);

    // The sky of the night gives 0.27 of the light of the day instead of 0.2
    CHECK(
        brightNight.get(15, 0).b == doctest::Approx(getUsualColor(15, 0, {0.1532f, 0.1532f, 0.3065f}).b).epsilon(0.03)
    );
    CHECK(brightNight.get(15, 0).brightness() > night.get(15, 0).brightness() * 1.1f);
}

TEST_CASE("A low sun colours the walls at its side") {
    const auto getWarmth = [](const LightColors::Color& color) { return color.r / color.b; };
    // It sets in the west and rises in the east
    const LightColors dusk = getColors(0.23f, Usual, true), dawn = getColors(0.77f, Usual, true);
    CHECK(getWarmth(dusk.get(15, 0, SkyPart::West)) > getWarmth(dusk.get(15, 0)) * 1.2f);
    CHECK(getWarmth(dusk.get(15, 0, SkyPart::East)) < getWarmth(dusk.get(15, 0)));
    CHECK(getDifference(dawn.get(15, 0, SkyPart::East), dusk.get(15, 0, SkyPart::West)) < 0.02f);

    for (SkyPart part : {SkyPart::NorthSouth, SkyPart::West, SkyPart::East}) {
        // At noon and at night there is nothing to colour them, nor where only a torch shines
        for (float timeOfDay : {0.f, 0.5f}) {
            const LightColors colors = getColors(timeOfDay, Usual, true);
            CHECK(getDifference(colors.get(15, 0, part), colors.get(15, 0)) == 0);
        }
        CHECK(getDifference(dusk.get(0, 10, part), dusk.get(0, 10)) == 0);
        const LightColors plain = getColors(0.23f, Usual, false);
        CHECK(getDifference(plain.get(15, 0, part), plain.get(15, 0)) == 0);
    }
}

TEST_CASE("Light between two levels has a colour between theirs") {
    const LightColors colors = getColors(0);
    CHECK(getDifference(colors.blend(7, 3), colors.get(7, 3)) == 0);
    CHECK(getDifference(colors.blend(15, 15), colors.get(15, 15)) == 0);
    const float low = colors.get(7, 3).brightness(), high = colors.get(8, 3).brightness();
    CHECK(colors.blend(7.5f, 3).brightness() == doctest::Approx((low + high) / 2));
    CHECK(colors.blend(7.25f, 3).brightness() == doctest::Approx(low * 0.75f + high * 0.25f));
}
