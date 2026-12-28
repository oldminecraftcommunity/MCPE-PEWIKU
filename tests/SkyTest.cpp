#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>

#include "MobArena.h"
#include "client/renderer/sky/CloudPattern.h"
#include "client/renderer/sky/CloudShadeMap.h"
#include "client/renderer/sky/SkyColors.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/NormalDayCycleDimension.h"

namespace {

constexpr int DayLength = Level::TICKS_PER_DAY;
constexpr int Zenith = 4800, Sunset = 10230, Dawn = 18570;

SkyColors getColors(int tick) {
    static NormalDayCycleDimension dimension;
    return SkyColors(dimension.getTimeOfDay(tick, 0), 0);
}

float getDifference(const Vec3& a, const Vec3& b) {
    return (std::max)({std::fabs(a.x - b.x), std::fabs(a.y - b.y), std::fabs(a.z - b.z)});
}

} // namespace

TEST_CASE("The colours of the sky change over the day without steps") {
    float largest = 0;
    SkyColors before = getColors(0);
    for (int tick = 1; tick <= DayLength; ++tick) {
        const SkyColors now = getColors(tick);
        for (float east : {-1.f, 0.f, 1.f}) {
            for (float hazeShare : {0.f, 0.5f, 1.f})
                largest =
                    (std::max)(largest,
                               getDifference(before.getSky(east, 0.2f, hazeShare), now.getSky(east, 0.2f, hazeShare)));
            largest = (std::max)(largest, getDifference(before.getCloud(east), now.getCloud(east)));
        }
        before = now;
    }
    CHECK(largest < 1 / 255.f);
}

TEST_CASE("The sky glows in the east in the morning and in the west in the evening") {
    const SkyColors dawn = getColors(Dawn), sunset = getColors(Sunset);
    CHECK(dawn.getHaze(1).x > dawn.getHaze(-1).x + 0.2f);
    CHECK(sunset.getHaze(-1).x > sunset.getHaze(1).x + 0.2f);
    for (int tick : {Zenith, static_cast<int>(Midnight)}) {
        const SkyColors colors = getColors(tick);
        CHECK(getDifference(colors.getHaze(-1), colors.getHaze(1)) == 0);
        CHECK(getDifference(colors.getCloud(-1), colors.getCloud(1)) == 0);
    }
}

TEST_CASE("A sky without sides has the same haze everywhere") {
    SkyColors colors = getColors(Sunset);
    colors.evenOut();
    CHECK(getDifference(colors.getHaze(-1), colors.getHaze(1)) == 0);
}

TEST_CASE("A sky is drawn anew only when it looks different") {
    CHECK(getColors(Zenith).looksLike(getColors(Zenith + 1000)));
    CHECK_FALSE(getColors(Sunset).looksLike(getColors(Sunset + 20)));
    CHECK_FALSE(getColors(Sunset).looksLike(getColors(Dawn)));
}

TEST_CASE("A dark place changes the haze but not the clouds") {
    SkyColors colors = getColors(Sunset);
    colors.dim(0.5f);
    CHECK_FALSE(colors.looksLike(getColors(Sunset)));
    CHECK(colors.hasCloudsLike(getColors(Sunset)));
    CHECK_FALSE(colors.hasCloudsLike(getColors(Sunset + 20)));
}

TEST_CASE("The clouds depend on the seed only") {
    const CloudPattern pattern(777), same(777), other(778);
    int different = 0;
    for (int x = -512; x < 512; x += 16)
        for (int z = -512; z < 512; z += 16) {
            const float fx = static_cast<float>(x), fz = static_cast<float>(z);
            CHECK(pattern.hasCloud(fx, fz) == same.hasCloud(fx, fz));
            CHECK(pattern.getDensity(fx, fz) == same.getDensity(fx, fz));
            if (pattern.hasCloud(fx, fz) != other.hasCloud(fx, fz)) ++different;
        }
    CHECK(different > 500);
}

TEST_CASE("The clouds leave most of the sky open and go from thin to dense smoothly") {
    constexpr int Size = 128, Cell = 16;
    for (int seed : {1, 2, 3, 777, 12345, -5}) {
        CAPTURE(seed);
        const CloudPattern pattern(seed);
        int clouds = 0;
        float thinnest = 1, densest = 0, largestStep = 0;
        for (int x = 0; x < Size; ++x) {
            for (int z = 0; z < Size; ++z) {
                const float fx = static_cast<float>(x * Cell), fz = static_cast<float>(z * Cell);
                if (pattern.hasCloud(fx, fz)) ++clouds;
                const float density = pattern.getDensity(fx, fz);
                thinnest = (std::min)(thinnest, density);
                densest = (std::max)(densest, density);
                for (float next : {pattern.getDensity(fx + Cell, fz), pattern.getDensity(fx, fz + Cell)})
                    largestStep = (std::max)(largestStep, std::fabs(next - density));
            }
        }
        const float share = static_cast<float>(clouds) / (Size * Size);
        CHECK(share > 0.15f);
        CHECK(share < 0.45f);
        CHECK(thinnest < 0.02f);
        CHECK(densest > 0.98f);
        CHECK(largestStep < 0.4f);
    }
}

TEST_CASE("Each day has the next phase of the moon") {
    MobArena arena;
    for (int day = 0; day < 10; ++day) {
        arena.level.setTime(day * DayLength + Midnight);
        CHECK(arena.level.getMoonPhase() == day % 8);
    }
    arena.level.setTime(Midnight);
    CHECK(arena.level.getMoonBrightness() == 1);
    arena.level.setTime(4 * DayLength + Midnight);
    CHECK(arena.level.getMoonBrightness() == 0);
}

TEST_CASE("A creative world has day and night, and they can be stopped") {
    ArenaStorage storage;
    RakNetInstance network;
    ServerLevel level(&storage, "creative", LevelSettings(1, GameType::Creative), SharedConstants::GeneratorVersion);
    level.raknetInstance = &network;
    level.setTime(Midnight);
    CHECK(level.getTimeOfDay(0) == doctest::Approx(0.5f));
    level.getLevelData()->setStopTime(Zenith);
    CHECK(level.getTimeOfDay(0) == doctest::Approx(0));
}

TEST_CASE("Clouds shade the places under them, with soft edges") {
    const CloudPattern pattern(314);
    constexpr int X = -384, Z = 128, Width = CloudShadeMap::Width;
    const CloudShadeMap map(pattern, X, Z);
    int shaded = 0, open = 0;
    float largestStep = 0;
    for (int x = 40; x < Width - 40; x += 8)
        for (int z = 40; z < Width - 40; z += 8) {
            // Well inside a cloud or a gap
            int clouds = 0;
            for (int i = -2; i <= 2; ++i)
                for (int j = -2; j <= 2; ++j) {
                    const auto toCell = [](int place) { return std::floor(place / 16.0f) * 16 + 8; };
                    clouds += pattern.hasCloud(toCell(X + x + i * 8), toCell(Z + z + j * 8));
                }
            const float shade = map.get((float)x, (float)z);
            if (clouds == 25) {
                ++shaded;
                CHECK(shade > 0.2f);
            } else if (clouds == 0) {
                ++open;
                CHECK(shade == 0);
            }
            largestStep = (std::max)(largestStep, std::fabs(map.get(x + 1.0f, (float)z) - shade));
        }
    CHECK(shaded > 50);
    CHECK(open > 50);
    CHECK(largestStep < 0.12f);

    // The next map goes on where this one ends
    const CloudShadeMap next(pattern, X + 256, Z);
    CHECK(next.get(300, 500) == doctest::Approx(map.get(556, 500)));
}
