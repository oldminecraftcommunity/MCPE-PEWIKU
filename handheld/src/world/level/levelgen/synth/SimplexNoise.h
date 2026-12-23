#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN_SYNTH__SimplexNoise_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN_SYNTH__SimplexNoise_H__

class Random;

// Simplex noise of MCPE 0.11: the same random numbers give the same noise
class SimplexNoise
{
public:
    explicit SimplexNoise(Random& random);

    // From -1 to 1
    float getValue(float x, float y, float z) const;

private:
    float getCorner(int gradient, float x, float y, float z) const;

    unsigned char p[512];
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_LEVELGEN_SYNTH__SimplexNoise_H__*/
