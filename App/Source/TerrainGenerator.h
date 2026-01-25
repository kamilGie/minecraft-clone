#pragma once
#include <SimplexNoise.h>

namespace Mc {
    struct ChunkData;
    struct ChunkPos;
    class TerrainGenerator {
        SimplexNoise noiseBase;
        SimplexNoise noiseMountain;
        SimplexNoise noiseCave;
        SimplexNoise noiseRavine;
        SimplexNoise noiseOre;
        SimplexNoise noisePeaks;
    public:
        explicit TerrainGenerator(int seed=0) {}
        void FillChunk(Mc::ChunkData &data, const ChunkPos& chunkPos) const;
    };
}
