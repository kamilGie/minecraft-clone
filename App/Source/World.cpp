#include "Core/Renderer/VertexBufferLayout.h"
#include "World.h"
#include "Utils/directionVector.h"
#include "Utils/PositionTo.h"
#include "SimplexNoise.h"
#include "Core/Renderer/IndexBuffer.h"
#include "Core/Renderer/VertexArray.h"
#include "Core/Utils/arrayGet.h"
#include "glm/common.hpp"
#define GLM_ENABLE_EXPERIMENTAL
#include <ranges>

#include "Core/Log/Log.h"
#include "glm/gtx/dual_quaternion.hpp"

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

    void ChunkData::SetBlockType(int x, int y, int z, Block::Type newType) {
        *GetBlockPtr(x, y, z) = newType;
    }

    Block::Type ChunkData::GetBlockType(int x, int y, int z) const {
        if ((x >= 0 && x < CHUNK_WIDTH) && (y >= 0 && y < ChunkSizeY) && (z >= 0 && z < CHUNK_WIDTH))
            return blocks[x + z * CHUNK_WIDTH + y * CHUNK_AREA];
        return Block::Type::AIR;
        // assert(x >= 0 && x < CHUNK_WIDTH);
        // assert(y >= 0 && y < ChunkSizeY);
        // assert(z >= 0 && z < CHUNK_WIDTH);
    }

    Block::Type *ChunkData::GetBlockPtr(int x, int y, int z) {
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(y >= 0 && y < ChunkSizeY);
        assert(z >= 0 && z < CHUNK_WIDTH);
        return &blocks[x + z * CHUNK_WIDTH + y * CHUNK_AREA];
    }


    inline int mod(int a, int b) {
        return (a % b + b) % b;
    }


    Block::Type *World::blockAt(glm::vec3 position) const {
        auto chunkPos = PositionToChunkPos(position);
        int x = mod(int(position.x), CHUNK_WIDTH);
        int y = int(position.y);
        int z = mod(int(position.z), CHUNK_WIDTH);
        if (m_chunkDate.count(chunkPos)) {
            return m_chunkDate.at(chunkPos)->GetBlockPtr(x, y, z);
        }
        return nullptr;
    }

    std::vector<std::pair<ChunkData *, ChunkPos> > World::ChunksToDraw() {
        return m_chunksToDraw;
    }


    void World::renderChunks(glm::vec3 position) {
        auto centerChunkPos = PositionToChunkPos(position);
        m_position = position;
        if (centerChunkPos == lastChunkPos)
            return;

        m_chunksToDraw.clear();
        lastChunkPos = centerChunkPos;

        int createRadius = m_renderDistance + 1;
        for (int dx = -createRadius; dx <= createRadius; ++dx) {
            for (int dz = -createRadius; dz <= createRadius; ++dz) {
                ChunkPos chunkPos{centerChunkPos.x + dx, centerChunkPos.z + dz};
                if (!m_chunkDate.contains(chunkPos)) {
                    m_chunkDate[chunkPos] = std::make_unique<ChunkData>();
                    m_terrainGenerator.FillChunk(*m_chunkDate[chunkPos], chunkPos);
                }
                m_chunksToDraw.push_back({m_chunkDate.at(chunkPos).get(), chunkPos,});
            }
        }
    }

    void World::SetChunkMesh(ChunkData *data, ChunkPos chunkPos) {
        if (!data->isInited) { return; }
        if (!m_chunkDate.contains({chunkPos.x + 1, chunkPos.z})) { return; }
        if (!m_chunkDate.contains({chunkPos.x - 1, chunkPos.z})) { return; }
        if (!m_chunkDate.contains({chunkPos.x, chunkPos.z + 1})) { return; }
        if (!m_chunkDate.contains({chunkPos.x, chunkPos.z - 1})) { return; }
        data->pendingIndices.clear();
        data->pendingVertices.clear();

        assert(data->pendingIndices.empty());
        assert(data->pendingVertices.empty());
        int offset = 0;
        for (int x = 0; x < CHUNK_WIDTH; ++x) {
            for (int y = 0; y < ChunkSizeY; ++y) {
                for (int z = 0; z < ChunkSizeZ; ++z) {
                    const auto blockType = data->GetBlockType(x, y, z);
                    if (blockType == Block::Type::AIR) {
                        continue;
                    }
                    glm::vec3 blockPosition{x + chunkPos.x * CHUNK_WIDTH, y, z + chunkPos.z * ChunkSizeZ};
                    for (const auto &face: Block::BlockFaces) {
                        auto directionVector = Mc::directionVector(face.faceDirection);
                        int nx = x + directionVector.x;
                        int ny = y + directionVector.y;
                        int nz = z + directionVector.z;
                        if (Block::TransparentBlocks.contains(data->GetBlockType(nx, ny, nz))) {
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
        data->meshReadyToUpload = true;
        LOG_TRACE("set chunk mesh for chunk ({0}, {1})",chunkPos.x,chunkPos.z);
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

    void World::BreakBlock(const glm::vec3 &pos, float m_damaging_time) {
        if (m_damaging_time < 0.3) {
            return;
        }

        for (const auto &chunkPos: ChunkPosToReload(pos)) {
            m_chunkDate[chunkPos]->isDirty = true;
        }

        SoundManager::Play(Block::BlockBreakSound.at(*blockAt(pos)));
        LOG_TRACE("break {0} at {1}", *blockAt(pos), pos);
        *blockAt(pos) = Block::Type::AIR;
    }

    void World::PlaceBlock(glm::vec3 pos, Block::Type blockType) const {
        if (pos.y >= ChunkSizeY - 1) {
            LOG_WARN("reach height limit");
            return;
        }
        if (*blockAt(pos) != Block::Type::AIR) {
            LOG_WARN("bad placing block math");
        }
        for (const auto &chunkPos: ChunkPosToReload(pos)) {
            m_chunkDate.at(chunkPos)->isDirty = true;
        }
        SoundManager::Play(Block::BlockPlaceSound.at(blockType));
        LOG_TRACE("place {0} at {1}", blockType, pos);
        *blockAt(pos) = blockType;
    }


    void World::ChunkGeneratingAndRendering() {
        auto centerChunkPos = PositionToChunkPos(m_position);
        int renderRadius = m_renderDistance + 1;

        int createRadius = renderRadius + 1;
        int maxDist = createRadius;
        for (int dist = 0; dist <= maxDist; ++dist) {
            for (int dx = -createRadius; dx <= createRadius; ++dx) {
                for (int dz = -createRadius; dz <= createRadius; ++dz) {
                    if (abs(dx) + abs(dz) != dist) continue;
                    ChunkPos chunkPos{centerChunkPos.x + dx, centerChunkPos.z + dz};
                    if (auto it = m_chunkDate.find(chunkPos); it != m_chunkDate.end()) {
                        if (!it->second->isInited) {
                            m_terrainGenerator.FillChunk(*it->second, chunkPos);
                        }
                    }
                }
            }
        }

        createRadius = renderRadius ;
        maxDist = createRadius;
        for (int dist = 0; dist <= maxDist; ++dist) {
            for (int dx = -createRadius; dx <= createRadius; ++dx) {
                for (int dz = -createRadius; dz <= createRadius; ++dz) {
                    if (abs(dx) + abs(dz) != dist) continue;
                    ChunkPos chunkPos{centerChunkPos.x + dx, centerChunkPos.z + dz};
                    if (auto it = m_chunkDate.find(chunkPos); it != m_chunkDate.end()) {
                        if (it->second->isDirty) {
                            SetChunkMesh(m_chunkDate[chunkPos].get(), chunkPos);
                        }
                    }
                }
            }
        }
    }
}