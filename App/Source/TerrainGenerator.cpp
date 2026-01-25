#include "TerrainGenerator.h"
#include "World.h"

void Mc::TerrainGenerator::FillChunk(Mc::Chunk &data) {
        // --- USTAWIENIA ---
        const int WATER_LEVEL = 62;
        const float BASE_HEIGHT = 68.0f; // Trochę wyżej, żeby było więcej lądu

        // Skale szumu
        const float scaleBase = 0.005f;
        const float scalePeaks = 0.0015f; // Rzadkie góry
        const float scaleDetail = 0.015f;
        const float scaleCave = 0.02f;
        const float scaleRavine = 0.005f; // Rzadkość wejść do jaskiń
        const float scaleOre = 0.1f; // Gęsty szum dla rud

        glm::vec3 world_pos = {data.m_pos.x * CHUNK_WIDTH, 0.0f, data.m_pos.z * CHUNK_WIDTH};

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
                if (surfaceY >= ChunkSizeY) surfaceY = ChunkSizeY - 1;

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
                for (int y = 0; y < ChunkSizeY; ++y) {
                    data.blocks[x][y][z] = Block::Type::AIR; // Domyślnie powietrze

                    // Bedrock na dnie
                    if (y == 0) {
                        data.blocks[x][y][z] = Block::Type::BEDROCK;
                        continue;
                    }

                    // --- 5. LOGIKA JASKIŃ ---
                    bool isCave = false;
                    if (y <= surfaceY) {
                        // Ridged Noise (Tunele)
                        glm::vec3 cavePos = glm::vec3(globalX, float(y) * 1.5f, globalZ) * scaleCave;
                        float caveNoise = std::abs(noiseCave.noise(cavePos.x, cavePos.y, cavePos.z));

                        // Próg jaskiń (Im mniejszy, tym węższe i rzadsze)
                        float threshold = 0.035f; // ZMNIEJSZONE z 0.06 (mniej jaskiń)

                        // Zabezpieczenie powierzchni:
                        // Normalnie zatykamy jaskinie blisko powierzchni (y > surfaceY - 8),
                        // ALE jeśli jest 'hasSurfaceCrack' (szczelina), to pozwalamy na dziurę.
                        if (!hasSurfaceCrack && y > surfaceY - 8) {
                            threshold = 0.0f; // Brak jaskini tuż pod trawą
                        }

                        if (caveNoise < threshold) {
                            isCave = true;
                        }
                    }

                    // Jeśli to jaskinia -> zostawiamy AIR (ewentualnie lawa na dnie)
                    if (isCave) {
                        if (y < 8) data.blocks[x][y][z] = Block::Type::STONE;
                        continue;
                    }

                    // --- 6. RYSOWANIE TERENU (Jeśli nie jaskinia) ---
                    if (y <= surfaceY) {
                        if (y == surfaceY) {
                            data.blocks[x][y][z] = topBlock;
                        } else if (y > surfaceY - 4) {
                            data.blocks[x][y][z] = fillBlock;
                        } else {
                            // --- KAMIENIE I RUDY ---
                            data.blocks[x][y][z] = Block::Type::STONE;

                            // Diamenty (tylko głęboko w kamieniu)
                            if (y < 16) {
                                // Używamy szumu o wysokiej częstotliwości (scaleOre) do losowania
                                float oreVal = noiseOre.noise(globalX * scaleOre, float(y) * scaleOre,
                                                              globalZ * scaleOre);

                                // Bardzo rzadkie występowanie (> 0.85)
                                if (oreVal > 0.85f) {
                                    data.blocks[x][y][z] = Block::Type::DIAMOND_ORE;
                                }
                            }
                        }
                    }
                    // --- WODA (Jeśli dziura w terenie jest poniżej poziomu morza) ---
                    else if (y <= WATER_LEVEL) {
                        data.blocks[x][y][z] = Block::Type::WATER;
                    }
                }

                // Opcjonalnie: podmiana trawy pod wodą na ziemię
                if (surfaceY < WATER_LEVEL && data.blocks[x][surfaceY][z] == Block::Type::GRASS) {
                    data.blocks[x][surfaceY][z] = Block::Type::DIRT;
                }
            }
        }
        data.state = static_cast<int>(chunkState::toReload);
}
