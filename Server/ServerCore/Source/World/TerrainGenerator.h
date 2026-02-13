#pragma once
#include <random>
#include <SimplexNoise.h>


namespace Mc {
    struct LocalChunkContext;
    struct ChunkColumn;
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
        explicit TerrainGenerator(int seed=0):m_seed(seed) {}
        void FillChunk(ChunkColumn& data) const;
        void DecorateChunk(LocalChunkContext& ctx) const;
        void PropagadeLightChunk(LocalChunkContext& ctx) const;
    private:
        void TrySpawnTree(LocalChunkContext& ctx, int x, int y, int z, std::mt19937& rng) const;
        int m_seed;
    };
}
