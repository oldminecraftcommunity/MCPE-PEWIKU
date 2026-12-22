#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>

#include "client/renderer/LightColors.h"
#include "util/Mth.h"
#include "world/level/dimension/Dimension.h"

namespace {

LightColors getColors(float timeOfDay, float gamma = 0) {
    Mth::initMth();
    Dimension dimension;
    LightColors colors;
    colors.calculate(timeOfDay, dimension.getSunriseColor(timeOfDay, 0), gamma);
    return colors;
}

float getDifference(const LightColors::Color& a, const LightColors::Color& b) {
    return (std::max)({ std::fabs(a.r - b.r), std::fabs(a.g - b.g), std::fabs(a.b - b.b) });
}

} // namespace

TEST_CASE("Only a change in skylight or brightness invalidates the light texture") {
    LightColors light;
    CHECK(light.calculate(0, nullptr, 0));
    CHECK_FALSE(light.calculate(0.01f, nullptr, 0));
    CHECK(light.calculate(0.01f, nullptr, 0.5f));
    CHECK(light.calculate(0.5f, nullptr, 0.5f));
    CHECK_FALSE(light.calculate(0.51f, nullptr, 0.5f));
    const float dawn[] = {1, 0.7f, 0.4f, 0.5f};
    CHECK(light.calculate(0.51f, dawn, 0.5f));
    CHECK_FALSE(light.calculate(0.51f, dawn, 0.5f));
}

TEST_CASE("The light changes over the day without steps") {
    const int Ticks = 14400;
    float largest = 0;
    LightColors before = getColors(0);
    for (int tick = 1; tick <= Ticks; ++tick) {
        const LightColors now = getColors(static_cast<float>(tick) / Ticks);
        for (int sky = 0; sky < LightColors::Levels; ++sky)
            for (int block = 0; block < LightColors::Levels; ++block)
                largest = (std::max)(largest, getDifference(before.get(sky, block), now.get(sky, block)));
        before = now;
    }
    CHECK(largest < 1 / 255.f);
}

TEST_CASE("More light is never darker") {
    for (float gamma : { 0.f, 0.5f, 1.f }) {
        for (int hour = 0; hour < 24; ++hour) {
            const LightColors colors = getColors(hour / 24.f, gamma);
            bool isOrdered = true;
            for (int sky = 0; sky < LightColors::Levels; ++sky)
                for (int block = 0; block < LightColors::Levels; ++block) {
                    const float brightness = colors.get(sky, block).brightness();
                    isOrdered = isOrdered && brightness > 0 && brightness <= 1;
                    if (sky > 0) isOrdered = isOrdered && brightness >= colors.get(sky - 1, block).brightness();
                    if (block > 0) isOrdered = isOrdered && brightness >= colors.get(sky, block - 1).brightness();
                }
            CHECK(isOrdered);
        }
    }
}

TEST_CASE("Nights are blue, torches are warm, and the Brightness option lifts the dark") {
    const LightColors day = getColors(0), night = getColors(0.5f), brightNight = getColors(0.5f, 1);
    CHECK(day.get(15, 0).brightness() > 0.95f);
    CHECK(night.get(15, 0).b > night.get(15, 0).r);
    CHECK(night.get(0, 8).r > night.get(0, 8).b);
    // The time of day means nothing where the sky does not shine
    CHECK(getDifference(day.get(0, 8), night.get(0, 8)) == 0);

    CHECK(brightNight.get(15, 0).brightness() > night.get(15, 0).brightness() * 2);
    CHECK(getColors(0, 1).get(15, 0).brightness() < day.get(15, 0).brightness() + 0.02f);
}

TEST_CASE("Light between two levels has a colour between theirs") {
    const LightColors colors = getColors(0);
    CHECK(getDifference(colors.blend(7, 3), colors.get(7, 3)) == 0);
    CHECK(getDifference(colors.blend(15, 15), colors.get(15, 15)) == 0);
    const float low = colors.get(7, 3).brightness(), high = colors.get(8, 3).brightness();
    CHECK(colors.blend(7.5f, 3).brightness() == doctest::Approx((low + high) / 2));
    CHECK(colors.blend(7.25f, 3).brightness() == doctest::Approx(low * 0.75f + high * 0.25f));
}
