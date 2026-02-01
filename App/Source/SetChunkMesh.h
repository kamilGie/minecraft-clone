#pragma once
#include "World.h"
#include "Core/Log/Log.h"
#include <mdspan>
#include <chrono>
#include <ranges>

namespace Mc {
    struct LightNode {
        int x, y, z;
    };

    inline std::bitset<4> ComputeLight(const std::shared_ptr<ChunkSnapshot> &shared,
                                       std::optional<ChunkNeighbour> trigeringChunk) {
        std::bitset<4> res{};
        auto GetLightFromSnapshot = [shared](int x, int y, int z) -> uint8_t {
            if (x < 0) {
                return shared->left.GetLight(CHUNK_WIDTH - 1, y, z);
            }
            if (x >= CHUNK_WIDTH) {
                return shared->right.GetLight(0, y, z);
            }
            if (z >= CHUNK_WIDTH) {
                return shared->back.GetLight(x, y, 0);
            }
            if (z < 0) {
                return shared->front.GetLight(x, y, CHUNK_WIDTH - 1);
            }
            return shared->center.GetLight(x, y, z);
        };

        auto GetBlockTypeFromSnapshot = [shared](int x, int y, int z) -> Block::Type {
            if (x < 0) {
                return shared->left.GetBlockType(CHUNK_WIDTH - 1, y, z);
            }
            if (x >= CHUNK_WIDTH) {
                return shared->right.GetBlockType(0, y, z);
            }
            if (z >= CHUNK_WIDTH) {
                return shared->back.GetBlockType(x, y, 0);
            }
            if (z < 0) {
                return shared->front.GetBlockType(x, y, CHUNK_WIDTH - 1);
            }
            return shared->center.GetBlockType(x, y, z);
        };

        auto start = std::chrono::high_resolution_clock::now();

        std::queue<LightNode> lightQueue;

        if (!trigeringChunk.has_value()) {
            shared->center.light.fill(0);
            for (int x = 0; x < CHUNK_WIDTH; ++x) {
                for (int z = 0; z < CHUNK_WIDTH; ++z) {
                    bool sunlight = true;
                    for (int y = CHUNK_HEIGHT - 1; y >= 0; --y) {
                        Block::Type type = shared->center.GetBlockType(x, y, z);

                        if (Block::TransparentBlocks.contains(type)) {
                            if (sunlight) {
                                shared->center.SetLight(x, y, z, 15);
                                lightQueue.emplace(x, y, z);
                            }
                        } else {
                            sunlight = false;
                            break;
                        }
                    }
                }
            }
        }
        for (int y = 0; y < CHUNK_HEIGHT; ++y) {
            for (int i = 0; i < CHUNK_WIDTH; ++i) {
                // 1. LEFT (Sąsiad z lewej X-1 -> My X=0)
                // Sprawdzamy czy blok u nas (0, y, i) jest przezroczysty, żeby przyjąć światło
                if (Block::TransparentBlocks.contains(shared->center.GetBlockType(0, y, i))) {
                    if (auto light = shared->left.GetLight(CHUNK_WIDTH - 1, y, i);
                        light > shared->center.GetLight(0, y, i) + 1) {
                        shared->center.SetLight(0, y, i, light - 1);
                        lightQueue.emplace(0, y, i);
                    }
                }

                // 2. RIGHT (Sąsiad z prawej X+1 -> My X=15)
                if (Block::TransparentBlocks.contains(shared->center.GetBlockType(CHUNK_WIDTH - 1, y, i))) {
                    if (auto light = shared->right.GetLight(0, y, i);
                        light > shared->center.GetLight(CHUNK_WIDTH - 1, y, i) + 1) {
                        shared->center.SetLight(CHUNK_WIDTH - 1, y, i, light - 1);
                        lightQueue.emplace(CHUNK_WIDTH - 1, y, i);
                    }
                }

                // 3. BACK (Sąsiad z przodu Z-1 -> My Z=0)
                if (Block::TransparentBlocks.contains(shared->center.GetBlockType(i, y, 0))) {
                    if (auto light = shared->front.GetLight(i, y, CHUNK_WIDTH - 1);
                        light > shared->center.GetLight(i, y, 0) + 1) {
                        shared->center.SetLight(i, y, 0, light - 1);
                        lightQueue.emplace(i, y, 0);
                    }
                }

                // 4. FRONT (Sąsiad z tyłu Z+1 -> My Z=15)
                if (Block::TransparentBlocks.contains(shared->center.GetBlockType(i, y, CHUNK_WIDTH - 1))) {
                    if (auto light = shared->back.GetLight(i, y, 0);
                        light > shared->center.GetLight(i, y, CHUNK_WIDTH - 1) + 1) {
                        // POPRAWKA TUTAJ: Używamy 'i' jako X, a 'CHUNK_WIDTH-1' jako Z
                        shared->center.SetLight(i, y, CHUNK_WIDTH - 1, light - 1);
                        lightQueue.emplace(i, y, CHUNK_WIDTH - 1);
                    }
                }
            }
        }


        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed_seconds = end - start;
        LOG_TRACE("ComputeSunlight took: {0} s", elapsed_seconds.count());

        start = std::chrono::high_resolution_clock::now();
        while (!lightQueue.empty()) {
            auto [x, y, z] = lightQueue.front();
            lightQueue.pop();

            uint8_t currentLight = shared->center.GetLight(x, y, z);
            if (currentLight <= 1) continue;

            struct Offset {
                int dx, dy, dz;
            };
            const Offset neighbors[] = {
                {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}
            };
            for (const auto &offset: neighbors) {
                int nx = x + offset.dx;
                int ny = y + offset.dy;
                int nz = z + offset.dz;

                if (ny < 0 || ny >= CHUNK_HEIGHT) continue;

                if (uint8_t neighborLight = GetLightFromSnapshot(nx, ny, nz); neighborLight < currentLight - 1) {
                    if (Block::TransparentBlocks.contains(GetBlockTypeFromSnapshot(nx, ny, nz))) {
                        if (nx < 0) {
                            res[0] = true;
                            continue;
                        } // LEFT (-X)
                        if (nx >= CHUNK_WIDTH) {
                            res[1] = true;
                            continue;
                        } // RIGHT (+X)
                        if (nz < 0) {
                            res[2] = true;
                            continue;
                        } // FRONT (-Z)?
                        if (nz >= CHUNK_WIDTH) {
                            res[3] = true;
                            continue;
                        } // BACK (+Z)?
                        shared->center.SetLight(nx, ny, nz, currentLight - 1);
                        lightQueue.emplace(nx, ny, nz);
                    }
                }
            }
        }

        end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed_secondsQueue = end - start;
        LOG_TRACE("ComputeLightQueue took: {0} s", elapsed_secondsQueue.count());
        return res;
    }


    inline ChunkMeshResult SetChunkMesh(const ChunkSnapshot &data) {
        auto getBlockFast = [&](int x, int y, int z) -> Block::Type {
            if (y < 0 || y >= CHUNK_HEIGHT) return Block::Type::AIR;

            if (x < 0) return data.left.GetBlockType(CHUNK_WIDTH - 1, y, z);
            if (x >= CHUNK_WIDTH) return data.right.GetBlockType(0, y, z);
            if (z < 0) return data.front.GetBlockType(x, y, CHUNK_WIDTH - 1);
            if (z >= CHUNK_WIDTH) return data.back.GetBlockType(x, y, 0);

            return data.center.GetBlockType(x, y, z);
        };

        auto getLightFast = [&](int x, int y, int z) -> uint8_t {
            if (y < 0 || y >= CHUNK_HEIGHT) return 15;

            if (x < 0) return data.left.GetLight(CHUNK_WIDTH - 1, y, z);
            if (x >= CHUNK_WIDTH) return data.right.GetLight(0, y, z);
            if (z < 0) return data.front.GetLight(x, y, CHUNK_WIDTH - 1);
            if (z >= CHUNK_WIDTH) return data.back.GetLight(x, y, 0);

            return data.center.GetLight(x, y, z);
        };

        ChunkMeshResult result;
        result.pos = data.center.pos;
        result.updatedLight = data.center.light;
        assert(std::ranges::any_of(result.updatedLight, [](uint8_t l){ return l>0;}));
        int offset = 0;
        for (int y = 0; y < CHUNK_HEIGHT; ++y) {
            for (int x = 0; x < CHUNK_WIDTH; ++x) {
                for (int z = 0; z < CHUNK_WIDTH; ++z) {
                    const auto blockType = data.center.GetBlockType(x, y, z);
                    if (blockType == Block::Type::AIR) continue;

                    for (const auto &face: Block::BlockFaces) {
                        const glm::ivec3 dirVec = directionVector(face.faceDirection);
                        if (Block::TransparentBlocks.contains(getBlockFast(dirVec.x + x, dirVec.y + y, dirVec.z + z))) {
                            glm::vec3 blockPosition{
                                x + data.center.pos.x * CHUNK_WIDTH, y, z + data.center.pos.z * CHUNK_WIDTH
                            };
                            const auto textureAtlasUv = Block::BlockMeshFaces.at(blockType)[static_cast<int>(face.
                                faceDirection)];
                            for (auto vertex: face.vertices) {
                                result.vertices.emplace_back(vertex.position.x + blockPosition.x);
                                result.vertices.emplace_back(vertex.position.y + blockPosition.y);
                                result.vertices.emplace_back(vertex.position.z + blockPosition.z);
                                result.vertices.emplace_back((textureAtlasUv.first + vertex.uv[0]) * 16 / 512);
                                result.vertices.emplace_back((textureAtlasUv.second + vertex.uv[1]) * 16 / 256);
                                result.vertices.emplace_back(getLightFast(x + dirVec.x, y + dirVec.y, z + dirVec.z));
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
}
