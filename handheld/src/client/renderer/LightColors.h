#ifndef NET_MINECRAFT_CLIENT_RENDERER__LightColors_H__
#define NET_MINECRAFT_CLIENT_RENDERER__LightColors_H__

// The part of the sky that shines on a surface: on a wall that of its side, on everything else the whole one
enum class SkyPart { Whole, NorthSouth, West, East };

// The colour of every light at a time of day
class LightColors
{
public:
    static constexpr int Levels = 16;
    static constexpr int SkyParts = 4;
    // The values of the Brightness option, from the darkest to the brightest
    static constexpr int Brightnesses = 5;
    static constexpr int UsualBrightness = 2;

    struct Color {
        float brightness() const { return r * 0.3f + g * 0.59f + b * 0.11f; }

        float r, g, b;
    };

    // What is left of the whiteness of the fog of a long view where the camera has this much light
    static float getFogShare(int brightness, float light);

    // sunrise: its red, green, blue and share, 0 when there is none. brightness: the Brightness option.
    // hasSunnySides: whether the walls at the side of a low sun get its colour, and the others that of their sky.
    // Returns whether the colors changed
    bool calculate(float timeOfDay, const float* sunrise, int brightness, bool hasSunnySides);

    const Color& get(int sky, int block, SkyPart part = SkyPart::Whole) const {
        return colors[static_cast<int>(part)][sky][block];
    }
    // For light between two levels
    Color blend(float sky, float block) const;

private:
    void calculatePart(int part);

    float skyColors[SkyParts][3] = {};
    int brightness = -1;
    Color colors[SkyParts][Levels][Levels];
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__LightColors_H__*/
