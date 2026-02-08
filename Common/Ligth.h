#pragma once
#include <bitset>
#include <chrono>

#include "World/World.h"
#include "Utils/PositionTo.h"
#include "Log/Log.h"

namespace Mc {
    struct LocalLightContext {
        ChunkData *chunks[9] = {nullptr};
        int centerX, centerZ;
        std::bitset<9> chunkChanged{};

        LocalLightContext(ChunkMap &map, ChunkPos origin) {
            centerX = origin.x;
            centerZ = origin.z;

            int idx = 0;
            for (int dz = -1; dz <= 1; ++dz) {
                for (int dx = -1; dx <= 1; ++dx) {
                    Mc::ChunkPos p = {centerX + dx, centerZ + dz};
                    auto it = map.find(p);
                    if (it != map.end()) {
                        chunks[idx] = it->second.get();
                    } else {
                        chunks[idx] = nullptr; // Chunka nie ma
                    }
                    idx++;
                }
            }
        }

        Mc::ChunkData *GetChunkFast(int globalX, int globalZ) {
            int cx = globalX >> 4;
            int cz = globalZ >> 4;

            int dx = cx - centerX;
            int dz = cz - centerZ;
            if (static_cast<unsigned>(dx + 1) > 2 || static_cast<unsigned>(dz + 1) > 2) {
                return nullptr;
            }
            chunkChanged[(dx + 1) + (dz + 1) * 3] = true;
            return chunks[(dx + 1) + (dz + 1) * 3];
        }

        uint8_t GetLight(int gx, int gy, int gz) {
            if (gy < 0 || gy >= CHUNK_HEIGHT) return 15;

            ChunkData *c = GetChunkFast(gx, gz);
            if (!c) return 0;

            return c->GetLight(gx & 15, gy, gz & 15);
        }

        void SetLight(int gx, int gy, int gz, uint8_t val) {
            if (gy < 0 || gy >= 256) return;

            ChunkData *c = GetChunkFast(gx, gz);
            if (c) {
                c->SetLight(gx & 15, gy, gz & 15, val);
            }
        }

        Block::Type GetBlockType(int gx, int gy, int gz) {
            if (gy < 0 || gy >= CHUNK_HEIGHT) return Block::Type::AIR;

            ChunkData *c = GetChunkFast(gx, gz);
            if (!c) return Block::Type::AIR;

            return c->GetBlockType(gx & 15, gy, gz & 15);
        }
    };

    struct LightNode {
        int x, y, z;
    };


    inline std::vector<ChunkPos> LightUpdateAfterBlockChange(ChunkMap chunkData, BlockChange blockChange) {
        auto start = std::chrono::high_resolution_clock::now();
        int x = static_cast<int>(std::floor(blockChange.pos.x));
        int z = static_cast<int>(std::floor(blockChange.pos.z));
        int y = static_cast<int>(blockChange.pos.y);
        std::queue<LightNode> lightQueue;
        struct Offset {
            int dx, dy, dz;
        };
        const Offset neighbors[] = {
            {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}
        };

        LocalLightContext ctx(chunkData, PositionToChunkPos(blockChange.pos));
        if (Block::Properties[std::to_underlying(blockChange.newType) ].transparent) {
            uint8_t max_light = 0;
            for (auto n: neighbors) {
                max_light = std::max(max_light, ctx.GetLight(n.dx + x, n.dy + y, n.dz + z));
                // m_dirtyChunks.insert(PositionToChunkPos({n.dx + x, n.dy + y, n.dz + z}));
            }
            if (max_light >= 1) {
                ctx.SetLight(x, y, z, max_light - 1);
                lightQueue.emplace(x, y, z);
            }
            LOG_TRACE("block change: {0} newLightAtPlace {1}", blockChange.newType, max_light-1);
        } else {
            struct LightRemovalNode {
                int x, y, z;
                uint8_t light;
            };
            auto start = std::chrono::high_resolution_clock::now();
            uint8_t startLight = ctx.GetLight(x, y, z);

            std::queue<LightRemovalNode> blackQueue;
            blackQueue.emplace(x, y, z, startLight);

            auto [startX, startY, startZ, _] = blackQueue.front();
            ChunkPos originChunkPos = {startX >> 4, startZ >> 4};


            while (!blackQueue.empty()) {
                auto [bx, by, bz, currentVal] = blackQueue.front();
                blackQueue.pop();

                ctx.SetLight(bx, by, bz, 0);

                if (currentVal <= 1) continue;

                for (const auto &offset: neighbors) {
                    int nx = bx + offset.dx;
                    int ny = by + offset.dy;
                    int nz = bz + offset.dz;

                    if (ny < 0 || ny >= CHUNK_HEIGHT) continue;

                    ChunkData *nChunk = ctx.GetChunkFast(nx, nz);
                    if (!nChunk) continue;

                    int nlx = nx & 15;
                    int nlz = nz & 15;

                    if ( Block::Properties[std::to_underlying(nChunk->GetBlockType(nlx, ny, nlz)) ].transparent){
                        uint8_t neighborLight = nChunk->GetLight(nlx, ny, nlz);

                        if (neighborLight != 0 && neighborLight < currentVal) {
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

            uint8_t currentLight = ctx.GetLight(xl, yl, zl);
            if (currentLight <= 1) continue;
            for (const auto &offset: neighbors) {
                int nx = xl + offset.dx;
                int ny = yl + offset.dy;
                int nz = zl + offset.dz;

                if (ny < 0 || ny >= CHUNK_HEIGHT) continue;

                if (uint8_t neighborLight = ctx.GetLight(nx, ny, nz); neighborLight < currentLight - 1) {
                    if (Block::Properties[std::to_underlying(ctx.GetBlockType(nx, ny, nz)) ].transparent){
                        ctx.SetLight(nx, ny, nz, currentLight - 1);
                        lightQueue.emplace(nx, ny, nz);
                    }
                }
            }
        }
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed_seconds = end - start;
        LOG_TRACE("place block took {0} s", elapsed_seconds.count());
        std::vector<ChunkPos> dirtyChunks{};
        for (int x = 0; x < 3; x++) {
            for (int z = 0; z < 3; z++) {
                if (ctx.chunkChanged[x + z * 3]) {
                    dirtyChunks.emplace_back(ctx.chunks[x + z * 3]->pos);
                }
            }
        }
        LOG_TRACE("dirty chunks after block chagned {}", dirtyChunks.size());
        return dirtyChunks;
    }
}
