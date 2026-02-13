#pragma once
#include <iostream>

#include "Common/World/ChunkColumn.h"
#include "Serialize.h"

#include "Compress.h"

namespace Mc::Network::Serialize {
    template<>
    inline std::vector<uint8_t> Serialize(const ChunkColumn &chunkColumn) {
        PacketBuffer buffer;
        AppendValue(buffer, chunkColumn.pos.x);
        AppendValue(buffer, chunkColumn.pos.z);
        uint16_t sectionMask = 0;
        for (int i = 0; i < chunkColumn.chunkData.size(); i++) {
            if (chunkColumn.chunkData[i]) {
                sectionMask |= 1 << i;
            }
        }
        AppendValue(buffer, sectionMask);

        for (int i = 0; i < chunkColumn.chunkData.size(); i++) {
            if (sectionMask & (1 << i)) {
                const auto &section = chunkColumn.chunkData[i];
                const uint8_t *blockDataStart = reinterpret_cast<const uint8_t *>(section->blocks.data());
                size_t blockSize = section->blocks.size() * sizeof(Block::Type);
                buffer.insert(buffer.end(), blockDataStart, blockDataStart + blockSize);

                buffer.insert(buffer.end(), section->light.begin(), section->light.end());
            }
        }

        return Compress(buffer);
    }

    template<>
    inline ChunkColumn Deserialize(uint8_t *rawBuffer, size_t packetSize) {
        std::vector data{Decompress(rawBuffer,packetSize)};

        uint8_t *ptr = data.data();
        ChunkPos chunkPos;
        chunkPos.x = ReadValue<int>(ptr);
        chunkPos.z = ReadValue<int>(ptr);
        ChunkColumn chunkColumn{chunkPos};

        uint16_t sectionMask = ReadValue<uint16_t>(ptr);
        for (int i = 0; i < chunkColumn.chunkData.size(); i++) {
            if (sectionMask & (1 << i)) {
                auto chunkData = std::make_shared<ChunkData>();
                size_t blockSize = chunkData->blocks.size() * sizeof(Block::Type);
                std::memcpy(chunkData->blocks.data(), ptr, blockSize);
                ptr += blockSize;

                size_t lightSize = chunkData->light.size() * sizeof(uint8_t);
                std::memcpy(chunkData->light.data(), ptr, lightSize);
                ptr += lightSize;

                chunkColumn.chunkData[i] = std::move(chunkData);
            }
        }

        return chunkColumn;
    };
}
