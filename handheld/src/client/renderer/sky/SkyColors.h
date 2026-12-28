#pragma once

#include "../../../world/phys/Vec3.h"

// The colours of the sky and the clouds at a time of day. The haze is the edge of the sky, the fog over the world
// has the same colour. While the sun is low, the side of the sun differs from the rest.
class SkyColors
{
public:
    SkyColors() = default;
    // skyInHaze: how much of the colour overhead the haze of the day takes, from 0 to 1
    SkyColors(float timeOfDay, float skyInHaze);

    // Darkens the haze
    void dim(float brightness);
    // Over the cold land the air of the day is paler. share: from 0 to 1
    void chill(float share);
    // The haze becomes the same on all sides
    void evenOut();
    void toAnaglyph();

    // east is the x of a horizontal direction: from -1 to 1
    Vec3 getHaze(float east) const;
    // height: the sine of the angle over the horizon. hazeShare: from 1 at the edge of the sky to 0 above the haze
    Vec3 getSky(float east, float height, float hazeShare) const;
    Vec3 getCloud(float east) const;
    const Vec3& getZenith() const { return colors.zenith; }
    // From 0 away from the sun to 1 at its side
    float getGlow(float east) const;

    // The haze away from the sun and at its side, and the x of the side: 1 in the morning, -1 in the evening
    const Vec3& getHazeAway() const { return colors.haze; }
    const Vec3& getSunHaze() const { return colors.sunHaze; }
    float getSunSide() const { return sunSide; }

    // Whether no channel differs by more than half a step of the screen
    bool looksLike(const SkyColors& other) const;
    bool hasCloudsLike(const SkyColors& other) const;

    struct Palette {
        // The band is the brightest 14 degrees over the horizon
        Vec3 zenith, haze, sunHaze, band, sunBand, cloud, sunCloud;
        float bandShare = 0;
        // How much of skyInHaze counts
        float skyInHaze = 0;
    };

private:
    Palette colors;
    float sunSide = 1;
};
