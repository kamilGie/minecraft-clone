#pragma once
#include "World.h"
#include <bitset>

namespace Mc {
    struct LocalChunkContext {
        ChunkColumn *chunks[9] = {nullptr};
        int centerX, centerZ;
        std::bitset<9> chunkChanged{};

        LocalChunkContext(ChunkMap &map, ChunkPos origin) {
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
                        chunks[idx] = nullptr;
                    }
                    idx++;
                }
            }
        }

        Mc::ChunkColumn *GetChunkFast(int globalX, int globalZ) {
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

            ChunkColumn *c = GetChunkFast(gx, gz);
            if (!c) return 0;

            return c->GetLight(gx & 15, gy, gz & 15);
        }

        void SetLight(int gx, int gy, int gz, uint8_t val) {
            if (gy < 0 || gy >= 256) return;

            ChunkColumn *c = GetChunkFast(gx, gz);
            if (c) {
                c->SetLight(gx & 15, gy, gz & 15, val);
            }
        }

        Block::Type GetBlockType(int gx, int gy, int gz) {
            if (gy < 0 || gy >= CHUNK_HEIGHT) return Block::Type::AIR;

            ChunkColumn *c = GetChunkFast(gx, gz);
            if (!c) return Block::Type::AIR;

            return c->GetBlockType(gx & 15, gy, gz & 15);
        }

        void SetBlockType(int gx, int gy, int gz, Block::Type newType) {
            assert(gy >= 0 && gy < CHUNK_HEIGHT);

            ChunkColumn *c = GetChunkFast(gx, gz);
            assert(c);

            c->SetBlockType(gx & 15, gy, gz & 15, newType);
        }
    };
}
