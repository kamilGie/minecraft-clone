#pragma once
#include <SimplexNoise.h>

namespace Mc {
    struct ChunkData;
    struct ChunkPos;
    struct GeneratedChunkData;
    class TerrainGenerator {
        SimplexNoise noiseBase;
        SimplexNoise noiseMountain;
        SimplexNoise noiseCave;
        SimplexNoise noiseRavine;
        SimplexNoise noiseOre;
        SimplexNoise noisePeaks;
    public:
        explicit TerrainGenerator(int seed=0) {}
        void FillChunk(GeneratedChunkData& data) const;
    };
}
