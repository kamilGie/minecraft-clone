#include "Core/Renderer/VertexBufferLayout.h"
#include "World.h"
#include "Utils/directionVector.h"
#include "Utils/PositionTo.h"
#include "Core/Utils/arrayGet.h"
#include "glm/common.hpp"
#define GLM_ENABLE_EXPERIMENTAL

#include "Core/Log/Log.h"

namespace {
    constexpr int CHUNK_AREA = Mc::CHUNK_WIDTH * Mc::CHUNK_WIDTH;
}

namespace Mc {
    enum class ChunkDirection {
        FRONT, // -z
        BACK, // + z
        LEFT, // -x
        RIGHT, // + x
        COUNT
    };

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

    Block::Type World::GetBlockType(glm::vec3 position) const {
        ChunkPos chunkPos = PositionToChunkPos(position);

        int x = fast_mod(static_cast<int>(std::floor(position.x)));
        int z = fast_mod(static_cast<int>(std::floor(position.z)));
        int y = static_cast<int>(position.y);

        std::shared_lock lock(m_worldMutex);

        if (auto it = m_chunkData.find(chunkPos); it != m_chunkData.end()) {
            return it->second->GetBlockType(x, y, z);
        }
        return Block::Type::AIR;
    }


    bool World::SetChunkMesh(ChunkData *data, ChunkPos chunkPos) {
        ChunkData *neighbors[4] = {nullptr, nullptr, nullptr, nullptr};
        // 0: Left (-x), 1: Right (+x), 2: Front (-z), 3: Back (+z)

        {
            std::shared_lock lock(m_worldMutex);
            auto itL = m_chunkData.find({chunkPos.x - 1, chunkPos.z});
            if (itL != m_chunkData.end()) neighbors[0] = itL->second.get();

            auto itR = m_chunkData.find({chunkPos.x + 1, chunkPos.z});
            if (itR != m_chunkData.end()) neighbors[1] = itR->second.get();

            auto itF = m_chunkData.find({chunkPos.x, chunkPos.z - 1});
            if (itF != m_chunkData.end()) neighbors[2] = itF->second.get();

            auto itB = m_chunkData.find({chunkPos.x, chunkPos.z + 1});
            if (itB != m_chunkData.end()) neighbors[3] = itB->second.get();
        }

        if (!neighbors[0] || !neighbors[1] || !neighbors[2] || !neighbors[3]) return false;

        data->pendingIndices.clear();
        data->pendingVertices.clear();

        auto getBlockFast = [&](int x, int y, int z) -> Block::Type {
            if (y < 0 || y >= CHUNK_HEIGHT) return Block::Type::AIR;

            if (x < 0) return neighbors[0]->GetBlockType(CHUNK_WIDTH - 1, y, z);
            if (x >= CHUNK_WIDTH) return neighbors[1]->GetBlockType(0, y, z);
            if (z < 0) return neighbors[2]->GetBlockType(x, y, CHUNK_WIDTH - 1);
            if (z >= CHUNK_WIDTH) return neighbors[3]->GetBlockType(x, y, 0);

            return data->GetBlockType(x, y, z);
        };

        int offset = 0;
        for (int y = 0; y < CHUNK_HEIGHT; ++y) {
            for (int x = 0; x < CHUNK_WIDTH; ++x) {
                for (int z = 0; z < CHUNK_WIDTH; ++z) {
                    const auto blockType = data->GetBlockType(x, y, z);
                    if (blockType == Block::Type::AIR) continue;
                    for (const auto &face: Block::BlockFaces) {
                        const glm::ivec3 dirVec = directionVector(face.faceDirection);
                        if (Block::TransparentBlocks.contains(getBlockFast(dirVec.x + x, dirVec.y + y, dirVec.z + z))) {
                            glm::vec3 blockPosition{x + chunkPos.x * CHUNK_WIDTH, y, z + chunkPos.z * CHUNK_WIDTH};
                            const auto textureAtlasUv = Block::BlockMeshFaces.at(blockType)[static_cast<int>(face.
                                faceDirection)];
                            for (auto vertex: face.vertices) {
                                data->pendingVertices.emplace_back(vertex.position.x + blockPosition.x);
                                data->pendingVertices.emplace_back(vertex.position.y + blockPosition.y);
                                data->pendingVertices.emplace_back(vertex.position.z + blockPosition.z);
                                data->pendingVertices.emplace_back((textureAtlasUv.first + vertex.uv[0]) * 16 / 512);
                                data->pendingVertices.emplace_back((textureAtlasUv.second + vertex.uv[1]) * 16 / 256);
                                data->pendingVertices.emplace_back(15);
                            }
                            for (auto idx: Block::Face::indices) {
                                data->pendingIndices.push_back(idx + offset);
                            }
                            offset += 4;
                        }
                    }
                }
            }
        }
        data->isDirty = false;
        LOG_TRACE("set chunk mesh for chunk ({0}, {1})", chunkPos.x, chunkPos.z);
        return true;
    }

    void World::ProcessFinishedMeshes() {
        std::lock_guard lock(m_resultsMutex);
        for (auto & res : m_meshResults) {
            m_chunkData[res->pos]->pendingIndices = res->indices;
            m_chunkData[res->pos]->pendingVertices = res->vertices;
        }
        m_meshResults.clear();
    }

    void World::fillOffset() {
        const int renderDist = m_renderDistance.load();

        m_offsets.clear();
        m_offsets.reserve((2 * renderDist + 1) * (2 * renderDist + 1));

        for (int dx = -renderDist; dx <= renderDist; ++dx) {
            for (int dz = -renderDist; dz <= renderDist; ++dz) {
                m_offsets.push_back({dx, dz, static_cast<float>(dx * dx + dz * dz)});
            }
        }
        std::ranges::sort(m_offsets, [](const ChunkOffset &a, const ChunkOffset &b) {
            return a.distSq < b.distSq;
        });
    }

    std::vector<ChunkPos> ChunkPosToReload(glm::vec3 vec) {
        const ChunkPos mainChunkPos = PositionToChunkPos(vec);
        std::vector result{mainChunkPos};

        const int x = static_cast<int>(std::floor(vec.x));
        const int z = static_cast<int>(std::floor(vec.z));

        const int localX = fast_mod(x);
        const int localZ = fast_mod(z);
        if (localX == 0) {
            result.emplace_back(ChunkPos{mainChunkPos.x - 1, mainChunkPos.z});
        } else if (localX == CHUNK_WIDTH - 1) {
            result.emplace_back(ChunkPos{mainChunkPos.x + 1, mainChunkPos.z});
        }

        if (localZ == 0) {
            result.emplace_back(ChunkPos{mainChunkPos.x, mainChunkPos.z - 1});
        } else if (localZ == CHUNK_WIDTH - 1) {
            result.emplace_back(ChunkPos{mainChunkPos.x, mainChunkPos.z + 1});
        }

        return result;
    }

    void World::SetBlockType(const glm::vec3 position, const Block::Type newType) {
        ChunkPos chunkPos = PositionToChunkPos(position);
        int x = fast_mod(static_cast<int>(std::floor(position.x)));
        int z = fast_mod(static_cast<int>(std::floor(position.z)));
        int y = static_cast<int>(position.y);

        std::shared_lock lock(m_worldMutex);

        auto it = m_chunkData.find(chunkPos);
        if (it != m_chunkData.end()) {
            it->second->SetBlockType(x, y, z, newType);
        }

        for (const auto &neighbourPos: ChunkPosToReload(position)) {
            auto itNeigh = m_chunkData.find(neighbourPos);
            if (itNeigh != m_chunkData.end()) {
                itNeigh->second->isDirty = true;
            }
        }
    }

    void World::GetChunksToDraw(std::vector<std::pair<ChunkData *, ChunkPos> > &outChunks) {
        std::lock_guard lock(m_drawListMutex);
        outChunks = m_chunksToDraw;
    }

    void World::RenderChunksLogic(glm::vec3 position) {
        auto centerChunkPos = PositionToChunkPos(position);
        m_mainChunkPos = {centerChunkPos.x, centerChunkPos.z};

        lastChunkPos = centerChunkPos;

        std::vector<std::pair<ChunkData *, ChunkPos> > newList;
        const int dist = m_renderDistance;

        {
            std::shared_lock lock(m_worldMutex);
            for (int dx = -dist; dx <= dist; ++dx) {
                for (int dz = -dist; dz <= dist; ++dz) {
                    ChunkPos pos{centerChunkPos.x + dx, centerChunkPos.z + dz};
                    auto it = m_chunkData.find(pos);
                    if (it != m_chunkData.end()) {
                        newList.push_back({it->second.get(), pos});
                    }
                }
            }
        }

        {
            std::lock_guard lock(m_drawListMutex);
            m_chunksToDraw = std::move(newList);
        }
    }


    void World::BreakBlock(const glm::vec3 &pos, float m_damaging_time) {
        Block::Type blockType = GetBlockType(pos);
        if (m_damaging_time < 0.3) {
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
        if (GetBlockType(pos) != Block::Type::AIR) {
            LOG_WARN("bad placing block math");
        }
        SetBlockType(pos, blockType);
        SoundManager::Play(Block::BlockPlaceSound.at(blockType));
        LOG_TRACE("place {0} at {1}", blockType, pos);
    }

    void World::ChunkGeneratingLoop() {
        glm::ivec2 center = m_mainChunkPos.load();

        if (m_renderDistanceChange) {
            m_renderDistanceChange = false;
            fillOffset();
        }
        struct MeshTask {
            ChunkData *data;
            ChunkPos pos;
        };
        std::vector<MeshTask> meshTasks;

        {
            std::shared_lock lock(m_worldMutex);
            for (const auto &offset: m_offsets) {
                ChunkPos pos{center.x + offset.x, center.y + offset.z};

                auto it = m_chunkData.find(pos);
                if (it != m_chunkData.end() && it->second->isDirty) {
                    meshTasks.push_back({it->second.get(), pos});
                    if (meshTasks.size() > 16) break;
                }
            }
        }

        std::vector<bool> meshReadyToUpload;
        for (const auto &task: meshTasks) {
            meshReadyToUpload.push_back(SetChunkMesh(task.data, task.pos));
        }

        int i = 0;
        for (const auto &task: meshTasks) {
            if (meshReadyToUpload[i++]) {
                task.data->meshReadyToUpload = true;
            }
        }

        // max 3 per frame to dont freeze near chunks
        int breakThreshold = 3;
        for (const auto &offset: m_offsets) {
            ChunkPos pos{center.x + offset.x, center.y + offset.z};

            bool exists = false;
            {
                std::shared_lock lock(m_worldMutex);
                exists = m_chunkData.contains(pos);
            }

            if (!exists) {
                auto newChunk = std::make_unique<ChunkData>();
                m_terrainGenerator.FillChunk(*newChunk, pos);

                {
                    std::unique_lock lock(m_worldMutex);
                    if (!m_chunkData.contains(pos)) {
                        m_chunkData[pos] = std::move(newChunk);
                        m_chunkData[pos]->isDirty = true;
                    }
                }
                breakThreshold--;
                if (breakThreshold <= 0) {
                    break;
                }
            }
        }
    }

    void World::OnImGuiRender() {
        int tempDist = m_renderDistance.load();
        if (ImGui::SliderInt("render distance", &tempDist, 1, 64)) {
            m_renderDistance = tempDist;
            m_renderDistanceChange = true;
        }
    }
}
