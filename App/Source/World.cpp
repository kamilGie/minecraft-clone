#include <imgui.h>
#include "World.h"
#include "Utils/directionVector.h"
#include "Utils/PositionTo.h"
#include "Core/Utils/arrayGet.h"
#include <glm/common.hpp>
#include <boost/asio/post.hpp>
#include <algorithm>
#define GLM_ENABLE_EXPERIMENTAL
#include "SetChunkMesh.h"
#include "Core/Log/Log.h"

namespace {
    constexpr int CHUNK_AREA = Mc::CHUNK_WIDTH * Mc::CHUNK_WIDTH;

    int fast_mod(const int x) {
        return x & (Mc::CHUNK_WIDTH - 1);
    }


    // LocalLightContext.h (lub wewnątrz World.cpp)

    struct LocalLightContext {
        Mc::ChunkData *chunks[9] = {nullptr}; // Grid 3x3: index = (dx+1) + (dz+1)*3
        int centerX, centerZ; // Współrzędne chunka centralnego

        LocalLightContext(Mc::World &world, Mc::ChunkPos origin) {
            centerX = origin.x;
            centerZ = origin.z;

            // Pobieramy wskaźniki RAZ.
            // Zakres od -1 do +1 względem chunka startowego.
            int idx = 0;
            for (int dz = -1; dz <= 1; ++dz) {
                for (int dx = -1; dx <= 1; ++dx) {
                    Mc::ChunkPos p = {centerX + dx, centerZ + dz};
                    auto it = world.m_chunkData.find(p);
                    if (it != world.m_chunkData.end()) {
                        chunks[idx] = it->second.get();
                    } else {
                        chunks[idx] = nullptr; // Chunka nie ma
                    }
                    idx++;
                }
            }
        }

        // Ultra szybki dostęp bez mapy
        Mc::ChunkData *GetChunkFast(int globalX, int globalZ) {
            // Szybka konwersja na koordynaty chunka (bit shift zamiast dzielenia)
            // Zakładamy CHUNK_WIDTH = 16 (przesunięcie bitowe >> 4)
            int cx = globalX >> 4;
            int cz = globalZ >> 4;

            // Obliczamy offset względem środka gridu (-1, 0, lub 1)
            int dx = cx - centerX;
            int dz = cz - centerZ;

            // Sprawdzamy czy mieści się w naszym cache 3x3
            // (używamy bitowego unsigned cast tricku do sprawdzenia zakresu jedną instrukcją)
            if (static_cast<unsigned>(dx + 1) > 2 || static_cast<unsigned>(dz + 1) > 2) {
                return nullptr; // Wyszliśmy poza zakres cache'u (rzadkie przy świetle 15)
            }

            // Mapujemy 2D (-1..1, -1..1) na 1D (0..8)
            // Wzór: (dx + 1) + (dz + 1) * 3
            return chunks[(dx + 1) + (dz + 1) * 3];
        }

        // Bezpośredni dostęp do światła
        uint8_t GetLight(int gx, int gy, int gz) {
            if (gy < 0 || gy >= 256) return 15; // Niebo lub void

            Mc::ChunkData *c = GetChunkFast(gx, gz);
            if (!c) return 0; // Chunk niezaładowany traktujemy jak ciemność

            // local coords: x & 15
            return c->GetLight(gx & 15, gy, gz & 15);
        }

        void SetLight(int gx, int gy, int gz, uint8_t val) {
            if (gy < 0 || gy >= 256) return;

            Mc::ChunkData *c = GetChunkFast(gx, gz);
            if (c) {
                c->SetLight(gx & 15, gy, gz & 15, val);
                // Tu można opcjonalnie dodać chunk do dirty set
            }
        }
    };
}

namespace Mc {
    void ChunkData::SetBlockType(int x, int y, int z, const Block::Type newType) {
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(y >= 0 && y < CHUNK_HEIGHT);
        assert(z >= 0 && z < CHUNK_WIDTH);
        blocks[x + z * CHUNK_WIDTH + y * CHUNK_AREA] = newType;
    }

    Block::Type ChunkData::GetBlockType(int x, int y, int z) const {
        if (y < 0 || y >= CHUNK_HEIGHT) { return Block::Type::AIR; }
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(z >= 0 && z < CHUNK_WIDTH);
        return blocks[x + z * CHUNK_WIDTH + y * CHUNK_AREA];
    }

    void ChunkData::SetLight(int x, int y, int z, uint8_t newLight) {
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(y >= 0 && y < CHUNK_HEIGHT);
        assert(z >= 0 && z < CHUNK_WIDTH);
        light[x + z * CHUNK_WIDTH + y * CHUNK_AREA] = newLight;
    }

    uint8_t ChunkData::GetLight(int x, int y, int z) const {
        if (y < 0 || y >= CHUNK_HEIGHT) { return 15; }
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(z >= 0 && z < CHUNK_WIDTH);
        return light[x + z * CHUNK_WIDTH + y * CHUNK_AREA];
    }

    Block::Type World::GetBlockAt(glm::vec3 position) const {
        ChunkPos chunkPos = PositionToChunkPos(position);

        int x = fast_mod(static_cast<int>(std::floor(position.x)));
        int z = fast_mod(static_cast<int>(std::floor(position.z)));
        int y = static_cast<int>(position.y);

        if (auto it = m_chunkData.find(chunkPos); it != m_chunkData.end()) {
            return it->second->GetBlockType(x, y, z);
        }
        return Block::Type::AIR;
    }

    void World::SetBlockType(const glm::vec3 position, const Block::Type newType) {
        ChunkPos chunkPos = PositionToChunkPos(position);
        {
            int x = fast_mod(static_cast<int>(std::floor(position.x)));
            int z = fast_mod(static_cast<int>(std::floor(position.z)));
            int y = static_cast<int>(position.y);

            auto it = m_chunkData.find(chunkPos);
            if (it != m_chunkData.end()) {
                it->second->SetBlockType(x, y, z, newType);
            }
        }

        auto start = std::chrono::high_resolution_clock::now();
        int x = std::floor(position.x);
        int z = std::floor(position.z);
        int y = static_cast<int>(position.y);
        std::queue<LightNode> lightQueue;
        struct Offset {
            int dx, dy, dz;
        };
        const Offset neighbors[] = {
            {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}
        };

        if (Block::TransparentBlocks.contains(newType)) {
            uint8_t max_light = 0;
            for (auto n: neighbors) {
                max_light = std::max(max_light, GetLightAt({n.dx + x, n.dy + y, n.dz + z}));
                m_dirtyChunks.insert(PositionToChunkPos({n.dx + x, n.dy + y, n.dz + z}));
            }
            if (max_light >= 1) {
                SetLight({x, y, z}, max_light - 1);
                lightQueue.emplace(x, y, z);
            }
            LOG_TRACE("block change: {0} newLightAtPlace {1}", newType, max_light-1);
        } else {
            struct LightRemovalNode {
                int x, y, z;
                uint8_t light;
            };
            auto start = std::chrono::high_resolution_clock::now();
            uint8_t startLight = GetLightAt({x, y, z});

            std::queue<LightRemovalNode> blackQueue;
            blackQueue.emplace(x, y, z, startLight);

            // 1. Inicjalizacja kontekstu przed pętlą
            // Pobieramy pozycję pierwszego elementu jako środek gridu
            auto [startX, startY, startZ, _] = blackQueue.front();
            ChunkPos originChunkPos = {startX >> 4, startZ >> 4};

            // To pobiera 9 pointerów. Kosztowne? Nie, to tylko 9 lookupów na CAŁY proces gaszenia światła.
            LocalLightContext ctx(*this, originChunkPos);

            while (!blackQueue.empty()) {
                auto [bx, by, bz, currentVal] = blackQueue.front();
                blackQueue.pop();

                // SZYBKI ZAPIS
                ctx.SetLight(bx, by, bz, 0);

                // Oznaczamy chunk jako dirty (możesz to zrobić też wewnątrz SetLight kontekstu)
                // Uwaga: Tutaj warto użyć wskaźnika z ctx, żeby nie szukać w mapie dirtyChunks
                // Ale dla uproszczenia zostawmy tak:
                m_dirtyChunks.insert({bx >> 4, bz >> 4});

                if (currentVal <= 1) continue;

                for (const auto &offset: neighbors) {
                    int nx = bx + offset.dx;
                    int ny = by + offset.dy;
                    int nz = bz + offset.dz;

                    if (ny < 0 || ny >= CHUNK_HEIGHT) continue;

                    // SZYBKI ODCZYT (Bez hash mapy!)
                    // Pobieramy wskaźnik do chunka raz
                    ChunkData *nChunk = ctx.GetChunkFast(nx, nz);
                    if (!nChunk) continue; // Chunk poza naszym cachem lub niezaładowany

                    int nlx = nx & 15;
                    int nlz = nz & 15;

                    // Sprawdzamy blok i światło bezpośrednio na wskaźniku
                    if (Block::TransparentBlocks.contains(nChunk->GetBlockType(nlx, ny, nlz))) {
                        uint8_t neighborLight = nChunk->GetLight(nlx, ny, nlz);

                        if (neighborLight != 0 && neighborLight < currentVal) {
                            // Dodajemy do kolejki
                            blackQueue.emplace(nx, ny, nz, neighborLight);
                        } else if (neighborLight >= currentVal) {
                            lightQueue.emplace(nx, ny, nz);
                        }
                    }
                }
            }

            auto end = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double> elapsed_seconds = end - start;
            LOG_TRACE("Compute black queue: {0} s", elapsed_seconds.count());
        }

        while (!lightQueue.empty()) {
            auto [xl, yl, zl] = lightQueue.front();
            lightQueue.pop();

            uint8_t currentLight = GetLightAt({xl, yl, zl});
            if (currentLight <= 1) continue;
            m_dirtyChunks.insert(PositionToChunkPos({xl, yl, zl}));

            for (const auto &offset: neighbors) {
                int nx = xl + offset.dx;
                int ny = yl + offset.dy;
                int nz = zl + offset.dz;

                if (ny < 0 || ny >= CHUNK_HEIGHT) continue;

                if (uint8_t neighborLight = GetLightAt({nx, ny, nz}); neighborLight < currentLight - 1) {
                    m_dirtyChunks.insert(PositionToChunkPos({nx, ny, nz}));
                    if (Block::TransparentBlocks.contains(GetBlockAt({nx, ny, nz}))) {
                        SetLight({nx, ny, nz}, currentLight - 1);
                        lightQueue.emplace(nx, ny, nz);
                    }
                }
            }
        }
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed_seconds = end - start;
        LOG_TRACE("place block took {0} s", elapsed_seconds.count());
    }

    uint8_t World::GetLightAt(glm::vec3 position) const {
        ChunkPos chunkPos = PositionToChunkPos(position);

        int x = fast_mod(static_cast<int>(std::floor(position.x)));
        int z = fast_mod(static_cast<int>(std::floor(position.z)));
        int y = static_cast<int>(position.y);

        if (auto it = m_chunkData.find(chunkPos); it != m_chunkData.end()) {
            return it->second->GetLight(x, y, z);
        }
        assert(false);
        return 0;
    }

    void World::SetLight(glm::vec3 position, uint8_t newLight) {
        ChunkPos chunkPos = PositionToChunkPos(position);
        int x = fast_mod(static_cast<int>(std::floor(position.x)));
        int z = fast_mod(static_cast<int>(std::floor(position.z)));
        int y = static_cast<int>(position.y);

        auto it = m_chunkData.find(chunkPos);
        if (it != m_chunkData.end()) {
            it->second->SetLight(x, y, z, newLight);
        } else {
            assert(false);
        }
    }


    std::vector<std::unique_ptr<ChunkMeshResult> > World::SyncAndGetReadyMeshes() {
        return m_meshResults.PopAll();;
    }

    void World::BreakBlock(const glm::vec3 &pos, float m_damaging_time) {
        Block::Type blockType = GetBlockAt(pos);
        if (m_damaging_time < 0.1) {
            return;
        }

        SetBlockType(pos, Block::Type::AIR);
        assert(Block::BlockBreakSound.contains(blockType));
        SoundManager::Play(Block::BlockBreakSound.at(blockType));
        LOG_TRACE("break {0} at {1}", blockType, pos);
    }

    void World::PlaceBlock(const glm::vec3 &pos, Block::Type blockType) {
        if (pos.y > CHUNK_HEIGHT - 1) {
            LOG_WARN("reach height limit");
            return;
        }
        if (pos.y < 0) {
            LOG_WARN("reach min height limit");
            return;
        }
        if (GetBlockAt(pos) != Block::Type::AIR) {
            LOG_WARN("bad placing block math");
        }
        SetBlockType(pos, blockType);
        SoundManager::Play(Block::BlockPlaceSound.at(blockType));
        LOG_TRACE("place {0} at {1}", blockType, pos);
    }

    int World::distance(ChunkPos chunkPos) {
        int dx = lastChunkPos.x - chunkPos.x;
        int dz = lastChunkPos.z - chunkPos.z;
        return dx * dx + dz * dz;
    }

    void World::Update(float deltaTime, glm::vec3 position) {
        for (auto &genChunk: m_generatedChunks.PopAll()) {
            const auto pos = genChunk->pos;
            m_updateQueue.Push({pos.x + 1, pos.z}, distance({pos.x + 1, pos.z}));
            m_updateQueue.Push({pos.x - 1, pos.z}, distance({pos.x - 1, pos.z}));
            m_updateQueue.Push({pos.x, pos.z + 1}, distance({pos.x, pos.z + 1}));
            m_updateQueue.Push({pos.x, pos.z - 1}, distance({pos.x, pos.z - 1}));
            m_chunkData[pos] = std::move(genChunk);
        }

        if (!m_dirtyChunks.empty() && m_activeThreadsCount < MAX_WORKER_THREADS) {
            auto start = std::chrono::high_resolution_clock::now();
            std::vector<std::shared_ptr<ChunkSnapshot> > snapshots;
            for (auto pos: m_dirtyChunks) {
                ChunkPos cPos = {pos.x, pos.z};
                ChunkPos lPos = {pos.x - 1, pos.z};
                ChunkPos rPos = {pos.x + 1, pos.z};
                ChunkPos fPos = {pos.x, pos.z - 1};
                ChunkPos bPos = {pos.x, pos.z + 1};

                assert(
                    m_chunkData.contains(cPos) && m_chunkData.contains(lPos) && m_chunkData.contains(rPos) &&
                    m_chunkData.contains(fPos) && m_chunkData.contains(bPos));
                auto snapshot = std::make_shared<ChunkSnapshot>();
                snapshot->center = *m_chunkData.at(cPos);
                snapshot->left = *m_chunkData.at(lPos);
                snapshot->right = *m_chunkData.at(rPos);
                snapshot->front = *m_chunkData.at(fPos);
                snapshot->back = *m_chunkData.at(bPos);
                snapshots.emplace_back(snapshot);
            }
            ++m_activeThreadsCount;
            boost::asio::post(m_backgroundPool, [this, snapshots] {
                std::vector<std::unique_ptr<ChunkMeshResult> > results;
                for (auto snapshot: snapshots) {
                    results.emplace_back(std::make_unique<ChunkMeshResult>(SetChunkMesh(*snapshot)));
                }
                for (auto &res: results) {
                    m_meshResults.Push(std::move(res));
                }
                --m_activeThreadsCount;
            });
            auto end = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double> elapsed_seconds = end - start;
            LOG_TRACE("posting dirty chunks took", elapsed_seconds.count());
        }
        m_dirtyChunks.clear();

        while (!m_updateQueue.Empty() && m_activeThreadsCount < MAX_WORKER_THREADS) {
            ChunkUpdateTask task = m_updateQueue.Pop();

            ChunkPos cPos = {task.pos.x, task.pos.z};
            ChunkPos lPos = {task.pos.x - 1, task.pos.z};
            ChunkPos rPos = {task.pos.x + 1, task.pos.z};
            ChunkPos fPos = {task.pos.x, task.pos.z - 1};
            ChunkPos bPos = {task.pos.x, task.pos.z + 1};
            if (
                m_chunkData.contains(cPos) &&
                m_chunkData.contains(lPos) &&
                m_chunkData.contains(rPos) &&
                m_chunkData.contains(fPos) &&
                m_chunkData.contains(bPos)
            ) {
                auto snapshot = std::make_shared<ChunkSnapshot>();

                snapshot->center = *m_chunkData.at(cPos);
                snapshot->left = *m_chunkData.at(lPos);
                snapshot->right = *m_chunkData.at(rPos);
                snapshot->front = *m_chunkData.at(fPos);
                snapshot->back = *m_chunkData.at(bPos);

                ++m_activeThreadsCount;
                boost::asio::post(m_backgroundPool, [this, snapshot,task] {
                    auto start = std::chrono::high_resolution_clock::now();
                    if (!task.placedBlock) {
                        ComputeLight(snapshot, task);
                    }
                    auto end = std::chrono::high_resolution_clock::now();
                    std::chrono::duration<double> elapsed_seconds = end - start;
                    LOG_TRACE("Compute Light took: {0} ms", elapsed_seconds.count());
                    auto res = std::make_unique<ChunkMeshResult>(SetChunkMesh(*snapshot));
                    m_meshResults.Push(std::move(res));
                    --m_activeThreadsCount;
                });
            }
        }

        auto centerChunkPos = PositionToChunkPos(position);
        if (centerChunkPos == lastChunkPos) return;
        lastChunkPos = centerChunkPos;

        m_chunksToDraw.clear();
        for (const auto &[x, z]: m_chunkOffsetIt) {
            const ChunkPos chunkPos{x + centerChunkPos.x, z + centerChunkPos.z};
            if (!m_chunkGenerated.contains(chunkPos)) {
                m_chunkGenerated.emplace(chunkPos);
                boost::asio::post(m_backgroundPool, [this , chunkPos] {
                    auto chunkData = std::make_unique<ChunkData>();
                    chunkData->pos = chunkPos;
                    m_terrainGenerator.FillChunk(*chunkData);
                    m_generatedChunks.Push(std::move(chunkData));
                });
            }
            m_chunksToDraw.push_back(chunkPos);
        }
    }

    void World::OnImGuiRender() {
        if (ImGui::SliderInt("render distance", &m_renderDistance, 1, 32)) {
            m_chunkOffsetIt.updateRenderDistance(m_renderDistance);
        }
    }
}
