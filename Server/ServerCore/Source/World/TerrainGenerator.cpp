#include "TerrainGenerator.h"
#include "Common/World/World.h"
#include "Common/Log/Log.h"
#include "Common/Utils/Timer.h"

void Mc::TerrainGenerator::FillChunk(ChunkData &data) const {
    Utils::Timer timer{"Generate chunk"};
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


    struct LightNode {
        int16_t x, y, z;
        uint8_t light;
    };

    std::vector<LightNode> lightQueue;
    lightQueue.reserve(CHUNK_VOLUME);

    for (int16_t x = 0; x < CHUNK_WIDTH; ++x) {
        for (int16_t z = 0; z < CHUNK_WIDTH; ++z) {
            bool sunlight = true;
            for (int y = CHUNK_HEIGHT - 1; y >= 0; --y) {
                Block::Type type = data.GetBlockType(x, y, z);

                if (Block::Properties[std::to_underlying(type)].transparent) {
                    if (sunlight) {
                        data.SetLight(x, y, z, 15);
                        lightQueue.push_back(LightNode{x, static_cast<int16_t>(y), z, 15});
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
            if (nx >= 0 && nx < CHUNK_WIDTH &&
                nz >= 0 && nz < CHUNK_WIDTH &&
                ny >= 0 && ny < CHUNK_HEIGHT) {
                if (data.GetLight(nx, ny, nz) < nextVal) {
                    if (Block::Properties[std::to_underlying(data.GetBlockType(nx, ny, nz)) ].transparent ) {
                        data.SetLight(nx, ny, nz, nextVal);
                        lightQueue.push_back({(int16_t) nx, (int16_t) ny, (int16_t) nz, nextVal});
                    }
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

    LOG_TRACE("filled chunk blocks for chunk ({0}, {1})", data.pos.x, data.pos.z);
}
