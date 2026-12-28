#pragma once

#include "../LightColors.h"
#include "../../../world/phys/Vec3.h"

// The shades of the clouds on the land and on all that stands on it. They move with the clouds.
class CloudShades
{
public:
    // For the frame. time: as for CloudRenderer; daylight: that of the open sky, from 0 to 1
    static void update(int seed, const Vec3& camera, double time, float daylight);
    static void clear() { strength = 0; }
    static void onGraphicsReset() { texture = 0; }

    static bool isAnywhere() { return strength > 0; }
    // The light of a place under them. sky: the level of its light of the sky
    static LightColors::Color shade(const LightColors::Color& light, float sky, const Vec3& place);

    // For ChunkShader: x and z that lead from the world to the map, and the strength
    static const Vec3& getPlace() { return place; }
    static float getStrength() { return strength; }
    // Binds CloudShadeMap to the texture unit in use
    static void bind();

private:
    static Vec3 place;
    static float strength;
    static unsigned int texture;
    static bool isTextureOld;
};
