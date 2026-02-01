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

    inline void ComputeLight(const std::shared_ptr<ChunkSnapshot> &shared) {
        constexpr uint8_t AREA_WIDTH = CHUNK_WIDTH * 3;
        auto GetLightFromSnapshot = [shared](int x, int y, int z) -> uint8_t {
            assert(x >= 0 && x < AREA_WIDTH);
            assert(y >= 0 && y < CHUNK_HEIGHT);
            assert(z >= 0 && z < AREA_WIDTH);
            if (x < CHUNK_WIDTH) {
                if (z < CHUNK_WIDTH) {
                    return shared->frontLeft.GetLight(x, y, z);
                }
                if (z < CHUNK_WIDTH * 2) {
                    return shared->left.GetLight(x, y, z - CHUNK_WIDTH);
                }
                return shared->backLeft.GetLight(x, y, z - CHUNK_WIDTH * 2);
            }
            if (x < CHUNK_WIDTH * 2) {
                if (z < CHUNK_WIDTH) {
                    return shared->front.GetLight(x - CHUNK_WIDTH, y, z);
                }
                if (z < CHUNK_WIDTH * 2) {
                    return shared->center.GetLight(x - CHUNK_WIDTH, y, z - CHUNK_WIDTH);
                }
                return shared->back.GetLight(x - CHUNK_WIDTH, y, z - CHUNK_WIDTH * 2);
            }
            if (z < CHUNK_WIDTH) {
                return shared->frontRight.GetLight(x - CHUNK_WIDTH * 2, y, z);
            }
            if (z < CHUNK_WIDTH * 2) {
                return shared->right.GetLight(x - CHUNK_WIDTH * 2, y, z - CHUNK_WIDTH);
            }
            return shared->backRight.GetLight(x - CHUNK_WIDTH * 2, y, z - CHUNK_WIDTH * 2);
        };

        auto GetBlockTypeFromSnapshot = [shared](int x, int y, int z) -> Block::Type {
            assert(x >= 0 && x < AREA_WIDTH);
            assert(y >= 0 && y < CHUNK_HEIGHT);
            assert(z >= 0 && z < AREA_WIDTH);
            if (x < CHUNK_WIDTH) {
                if (z < CHUNK_WIDTH) {
                    return shared->frontLeft.GetBlockType(x, y, z);
                }
                if (z < CHUNK_WIDTH * 2) {
                    return shared->left.GetBlockType(x, y, z - CHUNK_WIDTH);
                }
                return shared->backLeft.GetBlockType(x, y, z - CHUNK_WIDTH * 2);
            }
            if (x < CHUNK_WIDTH * 2) {
                if (z < CHUNK_WIDTH) {
                    return shared->front.GetBlockType(x - CHUNK_WIDTH, y, z);
                }
                if (z < CHUNK_WIDTH * 2) {
                    return shared->center.GetBlockType(x - CHUNK_WIDTH, y, z - CHUNK_WIDTH);
                }
                return shared->back.GetBlockType(x - CHUNK_WIDTH, y, z - CHUNK_WIDTH * 2);
            }
            if (z < CHUNK_WIDTH) {
                return shared->frontRight.GetBlockType(x - CHUNK_WIDTH * 2, y, z);
            }
            if (z < CHUNK_WIDTH * 2) {
                return shared->right.GetBlockType(x - CHUNK_WIDTH * 2, y, z - CHUNK_WIDTH);
            }
            return shared->backRight.GetBlockType(x - CHUNK_WIDTH * 2, y, z - CHUNK_WIDTH * 2);
        };

        auto SetLightFromSnapshot = [shared](int x, int y, int z, uint8_t newLight) {
            assert(x >= 0 && x < AREA_WIDTH);
            assert(y >= 0 && y < CHUNK_HEIGHT);
            assert(z >= 0 && z < AREA_WIDTH);
            if (x < CHUNK_WIDTH) {
                if (z < CHUNK_WIDTH) {
                    return shared->frontLeft.SetLight(x, y, z, newLight);
                }
                if (z < CHUNK_WIDTH * 2) {
                    return shared->left.SetLight(x, y, z - CHUNK_WIDTH, newLight);
                }
                return shared->backLeft.SetLight(x, y, z - CHUNK_WIDTH * 2, newLight);
            }
            if (x < CHUNK_WIDTH * 2) {
                if (z < CHUNK_WIDTH) {
                    return shared->front.SetLight(x - CHUNK_WIDTH, y, z, newLight);
                }
                if (z < CHUNK_WIDTH * 2) {
                    return shared->center.SetLight(x - CHUNK_WIDTH, y, z - CHUNK_WIDTH, newLight);
                }
                return shared->back.SetLight(x - CHUNK_WIDTH, y, z - CHUNK_WIDTH * 2, newLight);
            }
            if (z < CHUNK_WIDTH) {
                return shared->frontRight.SetLight(x - CHUNK_WIDTH * 2, y, z, newLight);
            }
            if (z < CHUNK_WIDTH * 2) {
                return shared->right.SetLight(x - CHUNK_WIDTH * 2, y, z - CHUNK_WIDTH, newLight);
            }
            return shared->backRight.SetLight(x - CHUNK_WIDTH * 2, y, z - CHUNK_WIDTH * 2, newLight);
        };

        auto start = std::chrono::high_resolution_clock::now();
        struct ChunkOffset {
            ChunkData *data;
            int offsetX, offsetZ;
        };
        ChunkOffset chunks[] = {
            {&shared->frontLeft, 0, 0}, {&shared->front, 16, 0}, {&shared->frontRight, 32, 0},
            {&shared->left, 0, 16}, {&shared->center, 16, 16}, {&shared->right, 32, 16},
            {&shared->backLeft, 0, 32}, {&shared->back, 16, 32}, {&shared->backRight, 32, 32}
        };

        std::queue<LightNode> lightQueue;

        for (const auto &chunkInfo: chunks) {
            ChunkData *chunk = chunkInfo.data;
            int globalOffX = chunkInfo.offsetX;
            int globalOffZ = chunkInfo.offsetZ;

            for (int x = 0; x < CHUNK_WIDTH; ++x) {
                for (int z = 0; z < CHUNK_WIDTH; ++z) {
                    bool sunlight = true;
                    for (int y = CHUNK_HEIGHT - 1; y >= 0; --y) {
                        Block::Type type = chunk->GetBlockType(x, y, z); // Bezpośrednie wywołanie!

                        if (Block::TransparentBlocks.contains(type)) {
                            if (sunlight) {
                                chunk->SetLight(x, y, z, 15);
                                lightQueue.emplace(globalOffX + x, y, globalOffZ + z);
                            }
                        } else {
                            sunlight = false;
                            break;
                        }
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

            uint8_t currentLight = GetLightFromSnapshot(x, y, z);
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

                if (ny < 0 || ny >= CHUNK_HEIGHT || nx < 0 || nx >= AREA_WIDTH || nz < 0 || nz >= AREA_WIDTH) continue;

                if (uint8_t neighborLight = GetLightFromSnapshot(nx, ny, nz); neighborLight < currentLight - 1) {
                    if (Block::TransparentBlocks.contains(GetBlockTypeFromSnapshot(nx, ny, nz))) {
                        SetLightFromSnapshot(nx, ny, nz, currentLight - 1);
                        lightQueue.emplace(nx, ny, nz);
                    }
                }
            }
        }

        end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed_secondsQueue = end - start;
        LOG_TRACE("ComputeLightQueue took: {0} s", elapsed_secondsQueue.count());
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
