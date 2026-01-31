#pragma once
#include "World.h"
#include "Core/Log/Log.h"
#include <mdspan>
#include <thread>
#include <chrono>

namespace Mc {
    inline void ComputeLight(const std::shared_ptr<ChunkSnapshot> &shared) {
        shared->center.light.fill(10);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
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
        const auto lightView = std::mdspan(data.center.light.data(), CHUNK_WIDTH, CHUNK_HEIGHT, CHUNK_WIDTH);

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
                                result.vertices.emplace_back(lightView[x,y,z]);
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
