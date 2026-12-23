#ifndef NET_MINECRAFT_CLIENT_RENDERER__LightColors_H__
#define NET_MINECRAFT_CLIENT_RENDERER__LightColors_H__

// The colour of every light at a time of day
class LightColors
{
public:
    static constexpr int Levels = 16;

    struct Color {
        float brightness() const { return r * 0.3f + g * 0.59f + b * 0.11f; }

        float r, g, b;
    };

    // sunrise: its red, green, blue and share, 0 when there is none. gamma: the Brightness option.
    // Returns whether the colors changed
    bool calculate(float timeOfDay, const float* sunrise, float gamma);

    const Color& get(int sky, int block) const { return colors[sky][block]; }
    // For light between two levels
    Color blend(float sky, float block) const;

private:
    float lastSky[3] = {};
    float lastGamma = -1;
    Color colors[Levels][Levels];
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__LightColors_H__*/
