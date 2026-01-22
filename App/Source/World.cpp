#include "Core/Renderer/VertexBufferLayout.h"
#include "World.h"

#include <iostream>

#include "Utils/directionVector.h"
#include "Utils/PositionTo.h"
#include "SimplexNoise.h"
#include "Core/Renderer/IndexBuffer.h"
#include "Core/Renderer/VertexArray.h"
#include "Core/Utils/arrayGet.h"
#include "glm/common.hpp"
#define GLM_ENABLE_EXPERIMENTAL
#include "glm/gtx/dual_quaternion.hpp"

namespace Mc {
    enum class ChunkDirection {
        FRONT, // -z
        BACK, // + z
        LEFT, // -x
        RIGHT, // + x
        COUNT
    };

    void Chunk::updateChunk() {
        reloadChunk();
    }

    Chunk::Chunk(ChunkPos chunk_pos, std::array<Chunk *, 4> neighbours) : m_neighbours(neighbours),
                                                                          m_pos(chunk_pos) {
        if (m_neighbours[static_cast<int>(ChunkDirection::FRONT)]) {
            m_neighbours[static_cast<int>(ChunkDirection::FRONT)]->m_neighbours[static_cast<int>(ChunkDirection::BACK)]
                    = this;
        }
        if (m_neighbours[static_cast<int>(ChunkDirection::BACK)]) {
            m_neighbours[static_cast<int>(ChunkDirection::BACK)]->m_neighbours[static_cast<int>(ChunkDirection::FRONT)]
                    = this;
        }

        if (m_neighbours[static_cast<int>(ChunkDirection::LEFT)]) {
            m_neighbours[static_cast<int>(ChunkDirection::LEFT)]->m_neighbours[static_cast<int>(ChunkDirection::RIGHT)]
                    = this;
        }

        if (m_neighbours[static_cast<int>(ChunkDirection::RIGHT)]) {
            m_neighbours[static_cast<int>(ChunkDirection::RIGHT)]->m_neighbours[static_cast<int>(ChunkDirection::LEFT)]
                    = this;
        }
    }

    void Chunk::init() {
        // --- GENERATORY ---
        SimplexNoise noiseBase; // Płaska baza (łąki)
        SimplexNoise noiseMountain; // Kształt gór
        SimplexNoise noisePeaks; // Maska: 0 = łąka, 1 = góra

        SimplexNoise noiseCave; // Jaskinie główne
        SimplexNoise noiseRavine; // Maska pęknięć (wejścia do jaskiń)
        SimplexNoise noiseOre; // Rozmieszczenie diamentów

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

        glm::vec3 world_pos = {m_pos.x * CHUNK_WIDTH, 0.0f, m_pos.z * CHUNK_WIDTH};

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
                    blocks[x][y][z] = Block::Type::AIR; // Domyślnie powietrze

                    // Bedrock na dnie
                    if (y == 0) {
                        blocks[x][y][z] = Block::Type::BEDROCK;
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
                        if (y < 8) blocks[x][y][z] = Block::Type::STONE;
                        continue;
                    }

                    // --- 6. RYSOWANIE TERENU (Jeśli nie jaskinia) ---
                    if (y <= surfaceY) {
                        if (y == surfaceY) {
                            blocks[x][y][z] = topBlock;
                        } else if (y > surfaceY - 4) {
                            blocks[x][y][z] = fillBlock;
                        } else {
                            // --- KAMIENIE I RUDY ---
                            blocks[x][y][z] = Block::Type::STONE;

                            // Diamenty (tylko głęboko w kamieniu)
                            if (y < 16) {
                                // Używamy szumu o wysokiej częstotliwości (scaleOre) do losowania
                                float oreVal = noiseOre.noise(globalX * scaleOre, float(y) * scaleOre,
                                                              globalZ * scaleOre);

                                // Bardzo rzadkie występowanie (> 0.85)
                                if (oreVal > 0.85f) {
                                    blocks[x][y][z] = Block::Type::DIAMOND_ORE;
                                }
                            }
                        }
                    }
                    // --- WODA (Jeśli dziura w terenie jest poniżej poziomu morza) ---
                    else if (y <= WATER_LEVEL) {
                        blocks[x][y][z] = Block::Type::WATER;
                    }
                }

                // Opcjonalnie: podmiana trawy pod wodą na ziemię
                if (surfaceY < WATER_LEVEL && blocks[x][surfaceY][z] == Block::Type::GRASS) {
                    blocks[x][surfaceY][z] = Block::Type::DIRT;
                }
            }
        }
        state = static_cast<int>(chunkState::toReload);
    }

    void Chunk::Bind() {
        VertexBufferLayout layout;
        layout.Push<float>(3);
        layout.Push<float>(2);
        layout.Push<float>(1);
        vao = std::make_unique<VertexArray>();
        vb = std::make_unique<VertexBuffer>(trangles.size());
        ib = std::make_unique<IndexBuffer>(indices.data(), indices.size());
        vb->subData(trangles.data(), 0, trangles.size());
        vao->addLayout(*vb, layout);
        state = static_cast<int>(chunkState::toDraw);
    }

    uint8_t Chunk::getLight(int x, int y, int z) const {
        if (CHUNK_WIDTH * CHUNK_WIDTH * CHUNK_WIDTH * ChunkSizeY < x + z * CHUNK_WIDTH + y * CHUNK_WIDTH * ChunkSizeY) {
            std::cout << "test\n";
        }
        return lightMap[x + z * CHUNK_WIDTH + y * CHUNK_WIDTH * ChunkSizeY];
    }

    void Chunk::setLight(int x, int y, int z, uint8_t lvl) {
        if (CHUNK_WIDTH * CHUNK_WIDTH * CHUNK_WIDTH * ChunkSizeY < x + z * CHUNK_WIDTH + y * CHUNK_WIDTH * ChunkSizeY) {
            std::cout << "test\n";
        }
        lightMap[x + z * CHUNK_WIDTH + y * CHUNK_WIDTH * ChunkSizeY] = lvl;
    }


    Block::Type Chunk::getBlockType(const glm::vec3 &blockPos, Block::FaceDirection faceDirection) const {
        if (faceDirection == Block::FaceDirection::COUNT) {
            return blocks[blockPos.x][blockPos.y][blockPos.z];
        }
        if (faceDirection == Block::FaceDirection::LEFT && blockPos.x == 0) {
            return m_neighbours[static_cast<int>(ChunkDirection::LEFT)]->blocks[CHUNK_WIDTH - 1][blockPos.y][blockPos.
                z];
        }
        if (faceDirection == Block::FaceDirection::RIGHT && blockPos.x == CHUNK_WIDTH - 1) {
            return m_neighbours[static_cast<int>(ChunkDirection::RIGHT)]->blocks[0][blockPos.y][blockPos.z];
        }

        if (faceDirection == Block::FaceDirection::FRONT && blockPos.z == 0) {
            return m_neighbours[static_cast<int>(ChunkDirection::FRONT)]->blocks[blockPos.x][blockPos.y][
                CHUNK_WIDTH - 1];
        }
        if (faceDirection == Block::FaceDirection::BACK && blockPos.z == CHUNK_WIDTH - 1) {
            return m_neighbours[static_cast<int>(ChunkDirection::BACK)]->blocks[blockPos.x][blockPos.y][0];
        }
        if (faceDirection == Block::FaceDirection::TOP && blockPos.y == ChunkSizeY - 1 ||
            faceDirection == Block::FaceDirection::BOTTOM && blockPos.y == 0) {
            return Block::Type::AIR;
        }

        const glm::ivec3 pos = blockPos + directionVector(faceDirection);
        return blocks[pos.x][pos.y][pos.z];
    }

    int Chunk::getBlockLight(const glm::vec3 &blockPos, Block::FaceDirection faceDirection) const {
        if (faceDirection == Block::FaceDirection::LEFT && blockPos.x == 0) {
            return m_neighbours[static_cast<int>(ChunkDirection::LEFT)]->getLight(
                CHUNK_WIDTH - 1, blockPos.y, blockPos.z);
        }
        if (faceDirection == Block::FaceDirection::RIGHT && blockPos.x == CHUNK_WIDTH - 1) {
            return m_neighbours[static_cast<int>(ChunkDirection::RIGHT)]->getLight(0, blockPos.y, blockPos.z);
        }

        if (faceDirection == Block::FaceDirection::FRONT && blockPos.z == 0) {
            return m_neighbours[static_cast<int>(ChunkDirection::FRONT)]->getLight(
                blockPos.x, blockPos.y, CHUNK_WIDTH - 1);
        }
        if (faceDirection == Block::FaceDirection::BACK && blockPos.z == CHUNK_WIDTH - 1) {
            return m_neighbours[static_cast<int>(ChunkDirection::BACK)]->getLight(blockPos.x, blockPos.y, 0);
        }
        if (faceDirection == Block::FaceDirection::TOP && blockPos.y == ChunkSizeY - 1 ||
            faceDirection == Block::FaceDirection::BOTTOM && blockPos.y == 0) {
            return 0;
        }

        const glm::ivec3 pos = blockPos + directionVector(faceDirection);
        return getLight(pos.x, pos.y, pos.z);
    }

    void Chunk::reloadChunk(bool main) {
        {
            for (auto n: m_neighbours) {
                if (!n || n->state == static_cast<int>(chunkState::toInit)) return;
            }
            trangles.clear();
            indices.clear();
            int offset = 0;
            for (int x = 0; x < CHUNK_WIDTH; ++x) {
                for (int y = 0; y < ChunkSizeY; ++y) {
                    for (int z = 0; z < ChunkSizeZ; ++z) {
                        const auto blockType = blocks[x][y][z];
                        if (blockType == Block::Type::AIR) {
                            continue;
                        }
                        glm::vec3 blockPosition{x + m_pos.x * CHUNK_WIDTH, y, z + m_pos.z * ChunkSizeZ};
                        for (const auto &face: Block::BlockFaces) {
                            if (Block::TransparentBlocks.count(getBlockType(glm::ivec3{x, y, z}, face.faceDirection))) {
                                const auto textureAtlasUv = Block::BlockMeshFaces.at(blockType)[static_cast<int>(face.
                                    faceDirection)];
                                for (auto vertex: face.vertices) {
                                    trangles.emplace_back(vertex.position.x + blockPosition.x);
                                    trangles.emplace_back(vertex.position.y + blockPosition.y);
                                    trangles.emplace_back(vertex.position.z + blockPosition.z);
                                    trangles.emplace_back((textureAtlasUv.first + vertex.uv[0]) * 16 / 512);
                                    trangles.emplace_back((textureAtlasUv.second + vertex.uv[1]) * 16 / 256);
                                    trangles.emplace_back(getBlockLight(glm::ivec3{x, y, z}, face.faceDirection));
                                }
                                for (auto idx: Block::Face::indices) {
                                    indices.push_back(idx + offset);
                                }
                                offset += 4;
                            }
                        }
                    }
                }
            }
        }
        state = static_cast<int>(chunkState::toBind);
    }

    inline int mod(int a, int b) {
        return (a % b + b) % b;
    }

    Block::Type *World::blockAt(glm::vec3 position) {
        auto chunkPos = PositionToChunkPos(position);
        int x = mod(int(position.x), CHUNK_WIDTH);
        int y = int(position.y);
        int z = mod(int(position.z), CHUNK_WIDTH);

        if (getChunk(chunkPos)) {
            return ArrayGet(getChunk(chunkPos).get()->blocks, x, y, z);
        }
        return nullptr;
    }

    std::vector<std::shared_ptr<Chunk> > World::ChunksToDraw() const {
        return chunksToDraw;
    }


    void World::renderChunks(glm::vec3 position) {
        auto centerChunkPos = PositionToChunkPos(position);
        m_position = position;
        if (centerChunkPos == lastChunkPos)
            return;

        chunksToDraw.clear();
        lastChunkPos = centerChunkPos;

        int createRadius = m_renderDistance + 1;
        for (int dx = -createRadius; dx <= createRadius; ++dx) {
            for (int dz = -createRadius; dz <= createRadius; ++dz) {
                ChunkPos chunkPos{centerChunkPos.x + dx, centerChunkPos.z + dz};
                if (!getChunk(chunkPos)) {
                    std::array<Chunk *, 4> neighbourChunks{};
                    if (chunks.count(ChunkPos{chunkPos.x, chunkPos.z - 1}) == 1) {
                        neighbourChunks[static_cast<int>(ChunkDirection::FRONT)] = chunks.at(ChunkPos{
                            chunkPos.x, chunkPos.z - 1
                        }).get();
                    }
                    if (chunks.count(ChunkPos{chunkPos.x, chunkPos.z + 1}) == 1) {
                        neighbourChunks[static_cast<int>(ChunkDirection::BACK)] = chunks.at(ChunkPos{
                            chunkPos.x, chunkPos.z + 1
                        }).get();
                    }
                    if (chunks.count(ChunkPos{chunkPos.x + 1, chunkPos.z}) == 1) {
                        neighbourChunks[static_cast<int>(ChunkDirection::RIGHT)] = chunks.at(ChunkPos{
                            chunkPos.x + 1, chunkPos.z
                        }).get();
                    }
                    if (chunks.count(ChunkPos{chunkPos.x - 1, chunkPos.z}) == 1) {
                        neighbourChunks[static_cast<int>(ChunkDirection::LEFT)] = chunks.at(ChunkPos{
                            chunkPos.x - 1, chunkPos.z
                        }).get();
                    }
                    chunks[chunkPos] = std::make_shared<Chunk>(chunkPos, neighbourChunks);
                }
                chunksToDraw.push_back(chunks.at(chunkPos));
            }
        }
    }

    void World::updateChunks() {
        auto centerChunkPos = PositionToChunkPos(m_position);
        for (int dx: {-1, 0, 1}) {
            for (int dz: {-1, 0, 1}) {
                ChunkPos chunkPos{centerChunkPos.x + dx, centerChunkPos.z + dz};
                if (auto chunk = getChunk(chunkPos)) {
                    if (chunk->state == static_cast<int>(chunkState::toUpdate)) {
                        calculateSunlight(chunk.get());
                    }
                }
            }
        }
        for (int dx: {-1, 0, 1}) {
            for (int dz: {-1, 0, 1}) {
                ChunkPos chunkPos{centerChunkPos.x + dx, centerChunkPos.z + dz};
                if (auto chunk = getChunk(chunkPos)) {
                    if (chunk->state == static_cast<int>(chunkState::toUpdate)) {
                        chunk->updateChunk();
                    }
                }
            }
        }
    }

    std::vector<ChunkPos> ChunkPosToReload(glm::vec3 vec) {
        ChunkPos mainChunkPos = PositionToChunkPos(vec);
        std::vector result{mainChunkPos};
        glm::vec3 values = glm::floor(vec);

        if (static_cast<int>(values.x) % CHUNK_WIDTH == 0) {
            result.emplace_back(ChunkPos{mainChunkPos.x - 1, mainChunkPos.z});
        } else if (static_cast<unsigned>(values.x) % CHUNK_WIDTH == CHUNK_WIDTH - 1) {
            result.emplace_back(ChunkPos{mainChunkPos.x + 1, mainChunkPos.z});
        }

        if (static_cast<int>(values.z) % CHUNK_WIDTH == 0) {
            result.emplace_back(ChunkPos{mainChunkPos.x, mainChunkPos.z - 1});
        } else if (static_cast<unsigned>(values.z) % CHUNK_WIDTH == CHUNK_WIDTH - 1) {
            result.emplace_back(ChunkPos{mainChunkPos.x, mainChunkPos.z + 1});
        }

        return result;
    }

    void World::attackingBlock(RaycastHit raycastHit, float m_damaging_time) {
        if (!raycastHit.hit) {
            return;
        }
        if ( m_damaging_time < 0.3) {
            return;
        }
        auto block = blockAt(raycastHit.blockPos);
        *block = Block::Type::AIR;
        for (const auto &chunkPos: ChunkPosToReload(raycastHit.blockPos)) {
            getChunk(chunkPos)->state = static_cast<int>(chunkState::toUpdate);
        }
    }


    glm::ivec3 getNeighbourPos(const glm::vec3 &hitPos, const glm::vec3 &rayDir) {
        glm::ivec3 block = glm::floor(hitPos);

        // pozycja lokalna w bloku [0..1)
        glm::vec3 local = hitPos - glm::vec3(block);

        // dystans do każdej ściany
        float dx = std::min(local.x, 1.0f - local.x);
        float dy = std::min(local.y, 1.0f - local.y);
        float dz = std::min(local.z, 1.0f - local.z);

        // wybieramy oś najbardziej "uderzoną"
        if (dx < dy && dx < dz) {
            return block + glm::ivec3(rayDir.x > 0 ? -1 : 1, 0, 0);
        }
        if (dy < dx && dy < dz) {
            return block + glm::ivec3(0, rayDir.y > 0 ? -1 : 1, 0);
        }
        return block + glm::ivec3(0, 0, rayDir.z > 0 ? -1 : 1);
    }

    void World::placingBlock(RaycastHit raycastHit, Block::Type blockType) {
        if (!raycastHit.hit) {
            return;
        }
        auto abbIntersectsBlockPos = [&](
            const glm::vec3 &playerPos,
            float halfWidth,
            float height,
            const glm::ivec3 &blockPos
        )-> bool {
            glm::vec3 playerMin = {
                playerPos.x - halfWidth,
                playerPos.y,
                playerPos.z - halfWidth
            };
            glm::vec3 playerMax = {
                playerPos.x + halfWidth,
                playerPos.y + height,
                playerPos.z + halfWidth
            };

            const auto blockMin = glm::vec3(blockPos);
            const glm::vec3 blockMax = blockMin + glm::vec3(1.0f);

            return playerMin.x < blockMax.x && playerMax.x > blockMin.x && playerMin.y < blockMax.y && playerMax.y >
                   blockMin.y && playerMin.z < blockMax.z && playerMax.z > blockMin.z;
        };

        // if (abbIntersectsBlockPos(m_position, playerHalfWidth, playerHeight, neighbourBlockPos)) {
        //     std::cout << "block intersects" << std::endl;
        //     break;
        // }
        if (raycastHit.blockPos.y == ChunkSizeY - 1) {
            std::cout << "reach height limit" << std::endl;
            return;
        }
        if (*blockAt(raycastHit.blockPos) != Block::Type::AIR) {
            std::cout << "bad placing block math" << std::endl;
        }
        // soundManager.play(Block::BlockPlaceSound.at(blocksEq[activeBlock]));
        for (const auto &chunkPos: ChunkPosToReload(raycastHit.blockPos + raycastHit.faceNormal)) {
            getChunk(chunkPos)->state = static_cast<int>(chunkState::toUpdate);
            *blockAt(raycastHit.blockPos + raycastHit.faceNormal) = blockType;
        }
    }

    RaycastHit World::getRaycastHit(const glm::vec3 &start, const glm::vec3 &dir, float maxDist) {
        glm::ivec3 mapPos = glm::floor(start);
        glm::vec3 rayDir = glm::normalize(dir);

        glm::vec3 deltaDist;
        deltaDist.x = (rayDir.x == 0) ? 1e30 : std::abs(1.0f / rayDir.x);
        deltaDist.y = (rayDir.y == 0) ? 1e30 : std::abs(1.0f / rayDir.y);
        deltaDist.z = (rayDir.z == 0) ? 1e30 : std::abs(1.0f / rayDir.z);

        glm::ivec3 step;
        glm::vec3 sideDist;

        if (rayDir.x < 0) {
            step.x = -1;
            sideDist.x = (start.x - mapPos.x) * deltaDist.x;
        } else {
            step.x = 1;
            sideDist.x = (mapPos.x + 1.0f - start.x) * deltaDist.x;
        }

        if (rayDir.y < 0) {
            step.y = -1;
            sideDist.y = (start.y - mapPos.y) * deltaDist.y;
        } else {
            step.y = 1;
            sideDist.y = (mapPos.y + 1.0f - start.y) * deltaDist.y;
        }

        if (rayDir.z < 0) {
            step.z = -1;
            sideDist.z = (start.z - mapPos.z) * deltaDist.z;
        } else {
            step.z = 1;
            sideDist.z = (mapPos.z + 1.0f - start.z) * deltaDist.z;
        }

        RaycastHit result = {{0, 0, 0}, {0, 0, 0}, false};

        int maxSteps = static_cast<int>(maxDist * 2.0f);

        for (int i = 0; i < maxSteps; i++) {
            if (sideDist.x < sideDist.y) {
                if (sideDist.x < sideDist.z) {
                    sideDist.x += deltaDist.x;
                    mapPos.x += step.x;
                    result.faceNormal = glm::ivec3(-step.x, 0, 0);
                } else {
                    sideDist.z += deltaDist.z;
                    mapPos.z += step.z;
                    result.faceNormal = glm::ivec3(0, 0, -step.z);
                }
            } else {
                if (sideDist.y < sideDist.z) {
                    sideDist.y += deltaDist.y;
                    mapPos.y += step.y;
                    result.faceNormal = glm::ivec3(0, -step.y, 0);
                } else {
                    sideDist.z += deltaDist.z;
                    mapPos.z += step.z;
                    result.faceNormal = glm::ivec3(0, 0, -step.z);
                }
            }

            if (auto block = blockAt(mapPos)) {
                if (*block != Block::Type::AIR) {
                    result.blockPos = mapPos;
                    result.hit = true;
                    return result;
                }
            }
        }

        return result;
    }


    void World::ChunkGeneratingAndRendering() {
        auto centerChunkPos = PositionToChunkPos(m_position);
        int renderRadius = m_renderDistance + 1;

        int createRadius = renderRadius + 1;
        int maxDist = createRadius;
        for (int dist = 0; dist <= maxDist; ++dist) {
            for (int dx = -createRadius; dx <= createRadius; ++dx) {
                for (int dz = -createRadius; dz <= createRadius; ++dz) {
                    if (abs(dx) + abs(dz) != dist) continue; // tylko obecna “warstwa”

                    ChunkPos chunkPos{centerChunkPos.x + dx, centerChunkPos.z + dz};
                    if (auto chunk = getChunk(chunkPos)) {
                        if (chunk->state == static_cast<int>(chunkState::toInit)) {
                            chunk->init();
                        }
                    }
                }
            }
        }

        for (int dist = 0; dist <= maxDist; ++dist) {
            for (int dx = -renderRadius; dx <= renderRadius; ++dx) {
                for (int dz = -renderRadius; dz <= renderRadius; ++dz) {
                    if (abs(dx) + abs(dz) != dist) continue;

                    ChunkPos chunkPos{centerChunkPos.x + dx, centerChunkPos.z + dz};
                    if (auto chunk = getChunk(chunkPos)) {
                        if (chunk->state == static_cast<int>(chunkState::toReload)) {
                            calculateSunlight(chunk.get());
                        }
                    }
                }
            }
        }


        for (int dist = 0; dist <= maxDist; ++dist) {
            for (int dx = -renderRadius; dx <= renderRadius; ++dx) {
                for (int dz = -renderRadius; dz <= renderRadius; ++dz) {
                    if (abs(dx) + abs(dz) != dist) continue;

                    ChunkPos chunkPos{centerChunkPos.x + dx, centerChunkPos.z + dz};
                    if (auto chunk = getChunk(chunkPos)) {
                        if (chunk->state == static_cast<int>(chunkState::toReload)) {
                            chunk->reloadChunk();
                        }
                    }
                }
            }
        }
    }

    void World::addChunk(ChunkPos chunkPos, std::shared_ptr<Chunk> chunk) {
        std::unique_lock lock(chunksMutex);
        chunks[chunkPos] = std::move(chunk);
    }

    void World::injectLightFromNeighbours(Chunk *currentChunk, std::queue<LightNode> &bfsQueue) {
        Chunk *leftChunk = currentChunk->m_neighbours[static_cast<int>(ChunkDirection::LEFT)];
        if (leftChunk) {
            for (int z = 0; z < ChunkSizeZ; z++) {
                for (int y = 0; y < ChunkSizeY; y++) {
                    if (leftChunk->getBlockType(glm::vec3(CHUNK_WIDTH - 1, y, z)) == Block::Type::AIR) {
                        int lvl = leftChunk->getLight(CHUNK_WIDTH - 1, y, z);
                        if (lvl > 0) {
                            bfsQueue.push({{CHUNK_WIDTH - 1, y, z}, leftChunk});
                        }
                    }
                }
            }
        }

        Chunk *rightChunk = currentChunk->m_neighbours[static_cast<int>(ChunkDirection::RIGHT)];
        if (rightChunk) {
            for (int z = 0; z < ChunkSizeZ; z++) {
                for (int y = 0; y < ChunkSizeY; y++) {
                    if (rightChunk->getBlockType(glm::vec3(0, y, z)) == Block::Type::AIR) {
                        int lvl = rightChunk->getLight(0, y, z);
                        if (lvl > 0) {
                            bfsQueue.push({{0, y, z}, rightChunk});
                        }
                    }
                }
            }
        }

        Chunk *frontChunk = currentChunk->m_neighbours[static_cast<int>(ChunkDirection::FRONT)];
        if (frontChunk) {
            for (int x = 0; x < CHUNK_WIDTH; x++) {
                for (int y = 0; y < ChunkSizeY; y++) {
                    if (frontChunk->getBlockType(glm::vec3(x, y, CHUNK_WIDTH - 1)) == Block::Type::AIR) {
                        int lvl = frontChunk->getLight(x, y, CHUNK_WIDTH - 1);
                        if (lvl > 0) {
                            bfsQueue.push({{x, y, CHUNK_WIDTH - 1}, frontChunk});
                        }
                    }
                }
            }
        }

        Chunk *backChunk = currentChunk->m_neighbours[static_cast<int>(ChunkDirection::BACK)];
        if (backChunk) {
            for (int x = 0; x < CHUNK_WIDTH; x++) {
                for (int y = 0; y < ChunkSizeY; y++) {
                    if (backChunk->getBlockType(glm::vec3(x, y, 0)) == Block::Type::AIR) {
                        int lvl = backChunk->getLight(x, y, 0);
                        if (lvl > 0) {
                            bfsQueue.push({{x, y, 0}, backChunk});
                        }
                    }
                }
            }
        }
    }


    void World::calculateSunlight(Chunk *chunk) {
        std::queue<LightNode> bfsQueue;

        for (int x = 0; x < CHUNK_WIDTH; x++) {
            for (int z = 0; z < ChunkSizeZ; z++) {
                bool sunBlocked = false;
                for (int y = ChunkSizeY - 1; y >= 0; y--) {
                    if (chunk->getBlockType(glm::vec3{x, y, z}) != Block::Type::AIR) {
                        sunBlocked = true;
                        chunk->setLight(x, y, z, 0);
                    } else {
                        if (!sunBlocked) {
                            chunk->setLight(x, y, z, 15);
                            bfsQueue.push({{x, y, z}, chunk}); // Dodaj do kolejki rozsiewania
                        } else {
                            chunk->setLight(x, y, z, 0);
                        }
                    }
                }
            }
        }

        injectLightFromNeighbours(chunk, bfsQueue);

        while (!bfsQueue.empty()) {
            LightNode node = bfsQueue.front();
            bfsQueue.pop();

            int currentLight = node.chunk->getLight(node.pos.x, node.pos.y, node.pos.z);
            if (currentLight <= 1) continue;

            for (auto face: Block::BlockFaces) {
                glm::ivec3 dir = directionVector(face.faceDirection);
                glm::ivec3 nPos = node.pos + dir;
                Chunk *nChunk = node.chunk;

                if (nPos.x < 0) {
                    nPos.x += CHUNK_WIDTH;
                    nChunk = node.chunk->m_neighbours[static_cast<int>(ChunkDirection::LEFT)];
                } else if (nPos.x >= CHUNK_WIDTH) {
                    nPos.x -= CHUNK_WIDTH;
                    nChunk = node.chunk->m_neighbours[static_cast<int>(ChunkDirection::RIGHT)];
                } else if (nPos.z < 0) {
                    nPos.z += CHUNK_WIDTH;
                    nChunk = node.chunk->m_neighbours[static_cast<int>(ChunkDirection::FRONT)];
                } else if (nPos.z >= CHUNK_WIDTH) {
                    nPos.z -= CHUNK_WIDTH;
                    nChunk = node.chunk->m_neighbours[static_cast<int>(ChunkDirection::BACK)];
                }
                if (nChunk == nullptr || nPos.y < 0 || nPos.y >= ChunkSizeY) {
                    continue;
                }


                if (nChunk->getBlockType(nPos) == Block::Type::AIR) {
                    if (nChunk->getLight(nPos.x, nPos.y, nPos.z) < currentLight - 1) {
                        nChunk->setLight(nPos.x, nPos.y, nPos.z, currentLight - 1);
                        bfsQueue.push({nPos, nChunk});
                    }
                }
            }
        }
    }

    std::shared_ptr<Chunk> World::getChunk(ChunkPos chunkPos) {
        std::shared_lock lock(chunksMutex);
        auto it = chunks.find(chunkPos);
        if (it != chunks.end()) return it->second;
        return nullptr;
    }
}
