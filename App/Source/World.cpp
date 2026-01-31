#include "Core/Renderer/VertexBufferLayout.h"
#include "World.h"
#include "Utils/directionVector.h"
#include "Utils/PositionTo.h"
#include "Core/Utils/arrayGet.h"
#include "glm/common.hpp"
#include "boost/asio/post.hpp"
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

    void GeneratedChunkData::SetBlockType(int x, int y, int z, const Block::Type newType) {
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(y >= 0 && y < CHUNK_HEIGHT);
        assert(z >= 0 && z < CHUNK_WIDTH);
        blocks[x + z * CHUNK_WIDTH + y * CHUNK_AREA] = newType;
    }

    Block::Type GeneratedChunkData::GetBlockType(int x, int y, int z) const {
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

        if (auto it = m_chunkData.find(chunkPos); it != m_chunkData.end()) {
            return it->second->GetBlockType(x, y, z);
        }
        return Block::Type::AIR;
    }

    World::World() {
        fillOffset();
    }


    ChunkMeshResult World::SetChunkMesh(GeneratedChunkData blocks, std::array<GeneratedChunkData, 4> nblocks) {
        auto getBlockFast = [&](int x, int y, int z) -> Block::Type {
            if (y < 0 || y >= CHUNK_HEIGHT) return Block::Type::AIR;

            if (x < 0) return nblocks[0].GetBlockType(CHUNK_WIDTH - 1, y, z);
            if (x >= CHUNK_WIDTH) return nblocks[1].GetBlockType(0, y, z);
            if (z < 0) return nblocks[2].GetBlockType(x, y, CHUNK_WIDTH - 1);
            if (z >= CHUNK_WIDTH) return nblocks[3].GetBlockType(x, y, 0);

            return blocks.GetBlockType(x, y, z);
        };

        ChunkMeshResult result;
        result.pos = blocks.pos;
        int offset = 0;
        for (int y = 0; y < CHUNK_HEIGHT; ++y) {
            for (int x = 0; x < CHUNK_WIDTH; ++x) {
                for (int z = 0; z < CHUNK_WIDTH; ++z) {
                    const auto blockType = blocks.GetBlockType(x, y, z);
                    if (blockType == Block::Type::AIR) continue;
                    for (const auto &face: Block::BlockFaces) {
                        const glm::ivec3 dirVec = directionVector(face.faceDirection);
                        if (Block::TransparentBlocks.contains(getBlockFast(dirVec.x + x, dirVec.y + y, dirVec.z + z))) {
                            glm::vec3 blockPosition{x + blocks.pos.x * CHUNK_WIDTH, y, z + blocks.pos.z * CHUNK_WIDTH};
                            const auto textureAtlasUv = Block::BlockMeshFaces.at(blockType)[static_cast<int>(face.
                                faceDirection)];
                            for (auto vertex: face.vertices) {
                                result.vertices.emplace_back(vertex.position.x + blockPosition.x);
                                result.vertices.emplace_back(vertex.position.y + blockPosition.y);
                                result.vertices.emplace_back(vertex.position.z + blockPosition.z);
                                result.vertices.emplace_back((textureAtlasUv.first + vertex.uv[0]) * 16 / 512);
                                result.vertices.emplace_back((textureAtlasUv.second + vertex.uv[1]) * 16 / 256);
                                result.vertices.emplace_back(15);
                            }
                            for (auto idx: Block::Face::indices) {
                                result.indices.push_back(idx + offset);
                            }
                            offset += 4;
                        }
                    }
                }
            }
        }
        LOG_TRACE("Set Chunk Mesh for {} {}", result.pos.x, result.pos.z);
        return result;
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

        auto it = m_chunkData.find(chunkPos);
        if (it != m_chunkData.end()) {
            it->second->SetBlockType(x, y, z, newType);
        }

        for (const auto &neighbourPos: ChunkPosToReload(position)) {
            auto itNeigh = m_chunkData.find(neighbourPos);
            if (itNeigh != m_chunkData.end()) {
                m_dirtyChunks.Push(neighbourPos);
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

        for (int dx = -dist; dx <= dist; ++dx) {
            for (int dz = -dist; dz <= dist; ++dz) {
                ChunkPos pos{centerChunkPos.x + dx, centerChunkPos.z + dz};
                auto it = m_chunkData.find(pos);
                if (it != m_chunkData.end()) {
                    newList.push_back({it->second.get(), pos});
                }
            }
        }

        m_chunksToDraw = std::move(newList);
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

    void World::UpdateChunkLoading(glm::vec3 position) {
        if (!m_meshResults.Empty()) {
            std::vector<std::unique_ptr<ChunkMeshResult> > results;
            m_meshResults.MoveAllTo(results);
            for (const auto &chunkMesh: results) {
                m_chunkData[chunkMesh->pos]->pendingIndices = chunkMesh->indices;
                m_chunkData[chunkMesh->pos]->pendingVertices = chunkMesh->vertices;
                m_chunkData[chunkMesh->pos]->meshReadyToUpload = true;
            }
        }

        if (!m_generatedChunks.Empty()) {
            std::vector<std::unique_ptr<GeneratedChunkData> > generatedChunks;
            m_generatedChunks.MoveAllTo(generatedChunks);
            for (const auto &genChunk: generatedChunks) {
                m_chunkData[genChunk->pos]->blocks = (genChunk->blocks);
                m_chunkData[genChunk->pos]->isInited = true;
                m_dirtyChunks.Push({genChunk->pos});
                m_dirtyChunks.Push({genChunk->pos.x + 1, genChunk->pos.z});
                m_dirtyChunks.Push({genChunk->pos.x - 1, genChunk->pos.z});
                m_dirtyChunks.Push({genChunk->pos.x, genChunk->pos.z + 1});
                m_dirtyChunks.Push({genChunk->pos.x, genChunk->pos.z - 1});
            }
        }

        if (!m_dirtyChunks.Empty()) {
            std::vector<ChunkPos> results;
            m_dirtyChunks.MoveAllTo(results);
            for (const auto &chunkMesh: results) {
                ChunkPos cPos = {chunkMesh.x, chunkMesh.z};
                ChunkPos lPos = {chunkMesh.x - 1, chunkMesh.z};
                ChunkPos rPos = {chunkMesh.x + 1, chunkMesh.z};
                ChunkPos fPos = {chunkMesh.x, chunkMesh.z - 1};
                ChunkPos bPos = {chunkMesh.x, chunkMesh.z + 1};
                if (
                    m_chunkData.contains(cPos) && m_chunkData.at(cPos)->isInited &&
                    m_chunkData.contains(lPos) && m_chunkData.at(lPos)->isInited &&
                    m_chunkData.contains(rPos) && m_chunkData.at(rPos)->isInited &&
                    m_chunkData.contains(fPos) && m_chunkData.at(fPos)->isInited &&
                    m_chunkData.contains(bPos) && m_chunkData.at(bPos)->isInited
                ) {
                    auto snapshot = std::make_shared<ChunkSnapshot>();

                    snapshot->center = {cPos, m_chunkData.at(cPos)->blocks};
                    snapshot->left = {lPos, m_chunkData.at(lPos)->blocks};
                    snapshot->right = {rPos, m_chunkData.at(rPos)->blocks};
                    snapshot->front = {fPos, m_chunkData.at(fPos)->blocks};
                    snapshot->back = {bPos, m_chunkData.at(bPos)->blocks};

                    boost::asio::post(m_threadPool, [this, snapshot] {
                        auto meshResult = SetChunkMesh(snapshot->center, {
                                                           snapshot->left,
                                                           snapshot->right,
                                                           snapshot->front,
                                                           snapshot->back
                                                       });
                        m_meshResults.Push(std::make_unique<ChunkMeshResult>(meshResult));
                    });
                }
            }
        }

        ChunkPos center = PositionToChunkPos(position);
        // if (center == lastChunkPos) return;
        // lastChunkPos = center;

        for (const auto &offset: m_offsets) {
            const ChunkPos chunkPos{offset.x+center.x, offset.z+center.z};
            if (!m_chunkData.contains(chunkPos)) {
                m_chunkData[chunkPos] = std::make_unique<ChunkData>();
                boost::asio::post(m_threadPool, [this , chunkPos] {
                    auto chunkData = std::make_unique<GeneratedChunkData>();
                    chunkData->pos = chunkPos;
                    m_terrainGenerator.FillChunk(*chunkData);
                    m_generatedChunks.Push(std::move(chunkData));
                });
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
