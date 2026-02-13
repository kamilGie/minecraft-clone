#include "ChunkColumn.h"

namespace {
    constexpr int CHUNK_AREA = Mc::CHUNK_WIDTH * Mc::CHUNK_WIDTH;
}

namespace Mc {

    void ChunkData::SetBlockType(int x, int y, int z, const Block::Type newType) {
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(y >= 0 && y < CHUNK_WIDTH);
        assert(z >= 0 && z < CHUNK_WIDTH);
        blocks[x + z * CHUNK_WIDTH + y * CHUNK_AREA] = newType;
    }

    Block::Type ChunkData::GetBlockType(int x, int y, int z) const {
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(y >= 0 && y < CHUNK_WIDTH);
        assert(z >= 0 && z < CHUNK_WIDTH);
        return blocks[x + z * CHUNK_WIDTH + y * CHUNK_AREA];
    }

    void ChunkData::SetLight(int x, int y, int z, uint8_t newLight) {
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(y >= 0 && y < CHUNK_WIDTH);
        assert(z >= 0 && z < CHUNK_WIDTH);
        light[x + z * CHUNK_WIDTH + y * CHUNK_AREA] = newLight;
    }

    uint8_t ChunkData::GetLight(int x, int y, int z) const {
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(y >= 0 && y < CHUNK_WIDTH);
        assert(z >= 0 && z < CHUNK_WIDTH);
        return light[x + z * CHUNK_WIDTH + y * CHUNK_AREA];
    }


    ChunkColumn::ChunkColumn(const ChunkColumn &other) {
        this->pos = other.pos;
        for (int i = 0; i <chunkData.size() ; i++) {
            if (other.chunkData[i] != nullptr) {
                this->chunkData[i] = std::make_shared<ChunkData>(*other.chunkData[i]);
            }
        }
    }

    ChunkColumn & ChunkColumn::operator=(const ChunkColumn &other) {
        if (this == &other) return *this;

        this->pos = other.pos;
        for (int i = 0; i <chunkData.size() ; i++) {
            if (other.chunkData[i] != nullptr) {
                this->chunkData[i] = std::make_shared<ChunkData>(*other.chunkData[i]);
            }
        }
        return *this;
    }

    void ChunkColumn::SetBlockType(int x, int y, int z, const Block::Type newType) {
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(y >= 0 && y < CHUNK_HEIGHT);
        assert(z >= 0 && z < CHUNK_WIDTH);
        if (!chunkData[y/CHUNK_WIDTH])  chunkData[y/CHUNK_WIDTH] = std::make_unique<ChunkData>();
        chunkData[y / CHUNK_WIDTH]->SetBlockType(x, y % CHUNK_WIDTH, z, newType);
    }

    Block::Type ChunkColumn::GetBlockType(int x, int y, int z) const {
        if (y < 0 || y >= CHUNK_HEIGHT || !chunkData[y/CHUNK_WIDTH]) { return Block::Type::AIR; }
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(z >= 0 && z < CHUNK_WIDTH);
        return chunkData[y / CHUNK_WIDTH]->GetBlockType(x, y % CHUNK_WIDTH, z);
    }

    void ChunkColumn::SetLight(int x, int y, int z, uint8_t newLight) {
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(y >= 0 && y < CHUNK_HEIGHT);
        assert(z >= 0 && z < CHUNK_WIDTH);
        if (!chunkData[y/CHUNK_WIDTH] && newLight!=15)  chunkData[y/CHUNK_WIDTH] = std::make_unique<ChunkData>();
        chunkData[y / CHUNK_WIDTH]->SetLight(x, y % CHUNK_WIDTH, z, newLight);
    }

    uint8_t ChunkColumn::GetLight(int x, int y, int z) const {
        if (y<0 || y >= CHUNK_HEIGHT || !chunkData[y/CHUNK_WIDTH]) { return 15; }
        assert(x >= 0 && x < CHUNK_WIDTH);
        assert(z >= 0 && z < CHUNK_WIDTH);
        return chunkData[y / CHUNK_WIDTH]->GetLight(x, y % CHUNK_WIDTH, z);
    }
}
