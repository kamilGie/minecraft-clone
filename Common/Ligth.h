#pragma once
#include "Common/World.h"

namespace Mc {
struct LocalLightContext {
        ChunkData *chunks[9] = {nullptr}; // Grid 3x3: index = (dx+1) + (dz+1)*3
        int centerX, centerZ; // Współrzędne chunka centralnego

        LocalLightContext(ChunkMap& map, ChunkPos origin) {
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
         Block::Type GetBlockType(int gx, int gy, int gz){
            if (gy < 0 || gy >= CHUNK_HEIGHT) return Block::Type::AIR;

            ChunkData *c = GetChunkFast(gx, gz);
            if (!c) return Block::Type::AIR;

            return c->GetBlockType(gx & 15, gy, gz & 15);
        }
    };
}
