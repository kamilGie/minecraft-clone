#pragma once
#include <SimplexNoise.h>

namespace Mc {
    struct Chunk;
    class TerrainGenerator {
        SimplexNoise noiseBase;
        SimplexNoise noiseMountain;
        SimplexNoise noiseCave;
        SimplexNoise noiseRavine;
        SimplexNoise noiseOre;
        SimplexNoise noisePeaks;
    public:
        TerrainGenerator(int seed=0) {}
        void FillChunk(Chunk& data);
    };
}
