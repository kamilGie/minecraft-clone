#include "TerrainGenerator.h"

#include "boost/core/data.hpp"
#include "Common/World/World.h"
#include "Common/Log/Log.h"
#include "Common/Utils/Timer.h"
#include "Common/World/LocalChunkContext.h"

void Mc::TerrainGenerator::FillChunk(ChunkData &data) const {
    Utils::Timer timer{std::format("Fill Chunk ({}, {})", data.pos.x, data.pos.z)};

    const int WATER_LEVEL = 62;
    const float BASE_HEIGHT = 68.0f;

    // Skale szumu
    const float scaleBase = 0.005f;
    const float scalePeaks = 0.0015f; // Rzadkie góry
    const float scaleDetail = 0.015f;
    const float scaleCave = 0.02f;
    const float scaleRavine = 0.005f; // Rzadkość wejść do jaskiń
    const float scaleOre = 0.1f; // Gęsty szum dla rud

    glm::vec3 world_pos = {data.pos.x * CHUNK_WIDTH, 0.0f, data.pos.z * CHUNK_WIDTH};

    for (int x = 0; x < CHUNK_WIDTH; ++x) {
        for (int z = 0; z < CHUNK_WIDTH; ++z) {
            float globalX = float(x) + world_pos.x;
            float globalZ = float(z) + world_pos.z;

            // --- 1. OBLICZANIE WYSOKOŚCI TERENU ---

            // A. Łąka (Podstawa) - Płasko, delikatne falowanie
            float baseVal = noiseBase.fractal(3, globalX * scaleBase, globalZ * scaleBase);
            float meadowH = baseVal * 4.0f;

            // B. Maska Gór - Gdzie mają wyrosnąć?
            float peakMask = noisePeaks.fractal(2, globalX * scalePeaks, globalZ * scalePeaks);
            peakMask += 0.1f; // Przesunięcie
            if (peakMask < 0) peakMask = 0;
            peakMask = std::pow(peakMask, 4.0f); // Bardzo mocne tłumienie - więcej łąk, góry tylko w ekstremach

            // C. Góry
            float mountainVal = noiseMountain.fractal(5, globalX * scaleDetail, globalZ * scaleDetail);
            float mountainH = mountainVal * 70.0f; // Góry do 70 bloków w górę

            // D. Finalna Wysokość
            float finalH = BASE_HEIGHT + meadowH + (mountainH * peakMask);
            int surfaceY = int(finalH);

            // Clamp
            if (surfaceY < 1) surfaceY = 1;
            if (surfaceY >= CHUNK_HEIGHT) surfaceY = CHUNK_HEIGHT - 1;

            // --- 2. DOBÓR BLOKU POWIERZCHNIOWEGO ---
            Block::Type topBlock = Block::Type::GRASS; // Domyślnie trawa (łąka)
            Block::Type fillBlock = Block::Type::DIRT;

            // Śnieg na szczytach
            if (surfaceY > 115) {
                topBlock = Block::Type::SNOW;
            } else if (surfaceY > 100) {
                topBlock = Block::Type::STONE; // Skała pod śniegiem
            }
            // Piasek TYLKO przy wodzie (Plaże)
            else if (surfaceY <= WATER_LEVEL + 2 && surfaceY >= WATER_LEVEL - 2) {
                topBlock = Block::Type::SAND;
                fillBlock = Block::Type::SAND;
            }

            // --- 3. CZY TU JEST WEJŚCIE DO JASKINI? (RAVINE/CRACK) ---
            // Losujemy miejsca, gdzie jaskinie mogą przebić powierzchnię
            float ravineVal = noiseRavine.fractal(2, globalX * scaleRavine, globalZ * scaleRavine);
            bool hasSurfaceCrack = (ravineVal > 0.6f); // 0.6 to próg rzadkości wejść

            // --- 4. WYPEŁNIANIE CHUNKA (Pętla Y) ---
            for (int y = 0; y < CHUNK_HEIGHT; ++y) {
                data.SetBlockType(x, y, z, Block::Type::AIR);

                // Bedrock na dnie
                if (y == 0) {
                    data.SetBlockType(x, y, z, Block::Type::BEDROCK);
                    continue;
                }

                // --- 5. LOGIKA JASKIŃ ---
                bool isCave = false;
                if (y <= surfaceY) {
                    // Ridged Noise (Tunele)
                    glm::vec3 cavePos = glm::vec3(globalX, float(y) * 1.5f, globalZ) * scaleCave;
                    float caveNoise = std::abs(noiseCave.noise(cavePos.x, cavePos.y, cavePos.z));

                    float threshold = 0.035f; // ZMNIEJSZONE z 0.06 (mniej jaskiń)

                    if (!hasSurfaceCrack && y > surfaceY - 8) {
                        threshold = 0.0f; // Brak jaskini tuż pod trawą
                    }

                    if (caveNoise < threshold) {
                        isCave = true;
                    }
                }

                if (isCave) {
                    if (y < 8) data.SetBlockType(x, y, z, Block::Type::STONE);
                    continue;
                }

                if (y <= surfaceY) {
                    if (y == surfaceY) {
                        data.SetBlockType(x, y, z, topBlock);
                    } else if (y > surfaceY - 4) {
                        data.SetBlockType(x, y, z, fillBlock);
                    } else {
                        data.SetBlockType(x, y, z, Block::Type::STONE);

                        if (y < 16) {
                            float oreVal = noiseOre.noise(globalX * scaleOre, float(y) * scaleOre,
                                                          globalZ * scaleOre);

                            // Bardzo rzadkie występowanie (> 0.85)
                            if (oreVal > 0.85f) {
                                data.SetBlockType(x, y, z, Block::Type::DIAMOND_ORE);
                            }
                        }
                    }
                } else if (y <= WATER_LEVEL) {
                    data.SetBlockType(x, y, z, Block::Type::WATER);
                }
            }
            if (surfaceY < WATER_LEVEL && data.GetBlockType(x, surfaceY, z) == Block::Type::GRASS) {
                data.SetBlockType(x, surfaceY, z, Block::Type::DIRT);
            }
        }
    }
}

void Mc::TerrainGenerator::TrySpawnTree(LocalChunkContext &ctx, int x, int y, int z, std::mt19937 &rng) const {
    int height = 5;

    for (int i = 0; i < height; ++i) {
        Block::Type block = ctx.GetBlockType(x, y + i, z);
        if (block != Block::Type::AIR && block != Block::Type::GRASS) {
            return;
        }
    }

    for (int ly = y + height - 3; ly <= y + height; ++ly) {
        int radius = (ly == y + height) ? 1 : 2;

        for (int lx = x - radius; lx <= x + radius; ++lx) {
            for (int lz = z - radius; lz <= z + radius; ++lz) {
                if (ctx.GetBlockType(lx, ly, lz) == Block::Type::AIR) {
                    ctx.SetBlockType(lx, ly, lz, Block::Type::OAK_LEAVES);
                }
            }
        }
    }

    for (int i = 0; i < height; ++i) {
        ctx.SetBlockType(x, y + i, z, Block::Type::OAK_LOG);
    }
}

void Mc::TerrainGenerator::DecorateChunk(LocalChunkContext &ctx) const {
    Mc::Utils::Timer timer("Decorate Chunk");
    int chunkSeed = hash_value(ctx.chunks[4]->pos);
    std::mt19937 rng(chunkSeed + m_seed);

    int worldXBase = ctx.centerX * CHUNK_WIDTH;
    int worldZBase = ctx.centerZ * CHUNK_WIDTH;

    const int GRID_SIZE = 4;

    const float forestScale = 0.008f;
    const float forestOffset = 5000.0f;

    for (int cx = 0; cx < CHUNK_WIDTH; cx += GRID_SIZE) {
        for (int cz = 0; cz < CHUNK_WIDTH; cz += GRID_SIZE) {
            int offsetX = rng() % GRID_SIZE;
            int offsetZ = rng() % GRID_SIZE;

            int localX = cx + offsetX;
            int localZ = cz + offsetZ;

            int globalX = worldXBase + localX;
            int globalZ = worldZBase + localZ;

            float density = noiseBase.noise((globalX + forestOffset) * forestScale,
                                            (globalZ + forestOffset) * forestScale);

            if (density < 0.2f) continue;

            if ((rng() % 100) < 40) continue;

            int surfaceY = -1;
            for (int y = CHUNK_HEIGHT - 1; y > 0; --y) {
                Block::Type t = ctx.GetBlockType(globalX, y, globalZ);
                if (t != Block::Type::AIR && t != Block::Type::OAK_LEAVES && t != Block::Type::OAK_LOG) {
                    surfaceY = y;
                    break;
                }
            }

            if (surfaceY > 50 && surfaceY < 100) {
                Block::Type ground = ctx.GetBlockType(globalX, surfaceY, globalZ);

                if (ground == Block::Type::GRASS || ground == Block::Type::DIRT) {
                    TrySpawnTree(ctx, globalX, surfaceY + 1, globalZ, rng);
                }
            }
        }
    }
}

void Mc::TerrainGenerator::PropagadeLightChunk(LocalChunkContext &ctx) const {
    Utils::Timer timer("Propagate Light");
    struct LightNode {
        int x, y, z;
        uint8_t light;
    };
    ChunkData *centralChunk = ctx.chunks[4];
    auto gx = ctx.centerX * CHUNK_WIDTH;
    auto gz = ctx.centerZ * CHUNK_WIDTH;

    std::vector<LightNode> lightQueue;
    lightQueue.reserve(CHUNK_VOLUME);

auto InjectSideLight = [&](int localX, int localZ) {
        if (ctx.GetLight(localX+gx,CHUNK_WIDTH-1, localZ+gz) == 0) {
            for (int y = CHUNK_HEIGHT - 1; y >= 0; --y) {
                if (Block::IsBlockingLight(ctx.GetBlockType(localX+gx, y, localZ+gz))) {
                    break;
                }
                ctx.SetLight(localX+gx, y, localZ+gz,15);
            }
        }
    };

    for (int i = 0; i < CHUNK_WIDTH; ++i) {
        InjectSideLight(-1, i);
        InjectSideLight(CHUNK_WIDTH , i);
        InjectSideLight(i, -1);
        InjectSideLight(i, CHUNK_WIDTH);
    }

    for (int16_t x = 0; x < CHUNK_WIDTH; ++x) {
        for (int16_t z = 0; z < CHUNK_WIDTH; ++z) {
            bool sunlight = true;
            for (int y = CHUNK_HEIGHT - 1; y >= 0; --y) {
                Block::Type type = centralChunk->GetBlockType(x, y, z);

                if (!Block::IsBlockingLight(type)) {
                    if (sunlight) {
                        centralChunk->SetLight(x, y, z, 15);
                        lightQueue.push_back(LightNode{x + gx, y, z + gz, 15});
                    }
                } else {
                    sunlight = false;
                    break;
                }
            }
        }
    }

    int queueHead = 0;
    while (queueHead < lightQueue.size()) {
        auto [x, y, z,currentLight] = lightQueue[queueHead++];

        if (currentLight <= 1) continue;

        uint8_t nextVal = currentLight - 1;

        auto CheckNeighbor = [&](int nx, int ny, int nz) {
            if (ctx.GetLight(nx, ny, nz) < nextVal) {
                if (!Block::IsBlockingLight(ctx.GetBlockType(nx, ny, nz))) {
                    ctx.SetLight(nx, ny, nz, nextVal);
                    lightQueue.push_back({(int16_t) nx, (int16_t) ny, (int16_t) nz, nextVal});
                }
            }
        };

        CheckNeighbor(x + 1, y, z);
        CheckNeighbor(x - 1, y, z);
        CheckNeighbor(x, y + 1, z);
        CheckNeighbor(x, y - 1, z);
        CheckNeighbor(x, y, z + 1);
        CheckNeighbor(x, y, z - 1);
    }
}
