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
#include "Core/Log/Log.h"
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


    Block::Type Chunk::getBlockType(const glm::vec3 &blockPos, Block::FaceDirection faceDirection) const {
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
                                    trangles.emplace_back(15);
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

    void World::BreakBlock(const glm::vec3 &pos, float m_damaging_time) {
        if (m_damaging_time < 0.3) {
            return;
        }

        for (const auto &chunkPos: ChunkPosToReload(pos)) {
            getChunk(chunkPos)->state = static_cast<int>(chunkState::toUpdate);
        }

        SoundManager::Play(Block::BlockBreakSound.at(*blockAt(pos)));
        LOG_TRACE("break {0} at {1}", *blockAt(pos), pos);
        *blockAt(pos) = Block::Type::AIR;
    }

    void World::PlaceBlock(glm::vec3 pos, Block::Type blockType) {
        if (pos.y >= ChunkSizeY - 1) {
            LOG_WARN("reach height limit");
            return;
        }
        if (*blockAt(pos) != Block::Type::AIR) {
            LOG_WARN("bad placing block math");
        }
        for (const auto &chunkPos: ChunkPosToReload(pos)) {
            getChunk(chunkPos)->state = static_cast<int>(chunkState::toUpdate);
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
                    if (abs(dx) + abs(dz) != dist) continue; // tylko obecna “warstwa”

                    ChunkPos chunkPos{centerChunkPos.x + dx, centerChunkPos.z + dz};
                    if (auto chunk = getChunk(chunkPos)) {
                        if (chunk->state == static_cast<int>(chunkState::toInit)) {
                            m_terrainGenerator.FillChunk(*chunk);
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

    std::shared_ptr<Chunk> World::getChunk(ChunkPos chunkPos) {
        std::shared_lock lock(chunksMutex);
        auto it = chunks.find(chunkPos);
        if (it != chunks.end()) return it->second;
        return nullptr;
    }
}
