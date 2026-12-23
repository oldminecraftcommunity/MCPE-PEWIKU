#ifndef NET_MINECRAFT_WORLD_LEVEL_BIOME__BiomeSource_H__
#define NET_MINECRAFT_WORLD_LEVEL_BIOME__BiomeSource_H__

//package net.minecraft.world.level.biome;

#include "../../../util/Random.h"
#include "../levelgen/synth/PerlinNoise.h"

using PerlinSimplexNoise = PerlinNoise;
class Level;
class Biome;
class ChunkPos;

class BiomeSource
{
protected:
    BiomeSource();

public:
    BiomeSource(Level* level);
    virtual ~BiomeSource();

    float* temperatures;
    float* downfalls;
    float* noises;

    int lenTemperatures;
    int lenDownfalls;
    int lenNoises;
    int lenBiomes;

    virtual Biome* getBiome(const ChunkPos& chunk);
    virtual Biome* getBiome(int x, int z);

    //virtual float getTemperature(int x, int z);

    // Note: The arrays returned here are temporary in the meaning that their
    //       contents might change in the future. If you need to SAVE the
    //       values, do a shallow copy to an array of your own.
    virtual float* getTemperatureBlock(/*float* temperatures, */ int x, int z, int w, int h);
    //virtual float* getDownfallBlock(/*float* downfalls, */int x, int z, int w, int h);
    virtual Biome** getBiomeBlock(int x, int z, int w, int h);

private:
    virtual Biome** getBiomeBlock(Biome** biomes, int x, int z, int w, int h);

    Biome** biomes;
    PerlinSimplexNoise* temperatureMap;
    PerlinSimplexNoise* downfallMap;
    PerlinSimplexNoise* noiseMap;

    Random rndTemperature;
    Random rndDownfall;
    Random rndNoise;

    static constexpr float zoom = 2 * 1;

    static constexpr float tempScale = zoom / 80.0f;
    static constexpr float downfallScale = zoom / 40.0f;
    static constexpr float noiseScale = 1 / 4.0f;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_BIOME__BiomeSource_H__*/
