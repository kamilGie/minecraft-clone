#pragma once
#include <iostream>

#include "Common/World/ChunkColumn.h"
#include "Seralize.h"
#include <lz4.h>

namespace Mc::Network::Serialize {
    inline std::vector<uint8_t> SerializeChunk(const ChunkColumn &chunkColumn) {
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

        int originalSize = static_cast<int>(buffer.size());

        int maxCompressedSize = LZ4_compressBound(originalSize);
        std::vector<uint8_t> packet(sizeof(int) + maxCompressedSize);
        std::memcpy(packet.data(), &originalSize, sizeof(int));

        int compressedSize = LZ4_compress_default(
            reinterpret_cast<const char *>(buffer.data()),
            reinterpret_cast<char *>(packet.data() + sizeof(int)),
            originalSize,
            maxCompressedSize
        );

        packet.resize(sizeof(int) + compressedSize);
        return packet;
    }

    inline ChunkColumn DeserializeChunk(uint8_t *rawBuffer, size_t packetSize) {
        ChunkColumn chunkColumn{};

        int originalSize;
        std::memcpy(&originalSize, rawBuffer, sizeof(int));

        std::vector<uint8_t> data(originalSize);

        int result = LZ4_decompress_safe(
            reinterpret_cast<const char*>(rawBuffer + sizeof(int)),
            reinterpret_cast<char*>(data.data()),
            static_cast<int>(packetSize - sizeof(int)),
            originalSize
        );

        if (result < 0) {
            std::cerr << "Blad dekompresji LZ4!" << std::endl;
            return chunkColumn;
        }

        const uint8_t *ptr = data.data();
        chunkColumn.pos.x = ReadValue<int>(ptr);
        chunkColumn.pos.z = ReadValue<int>(ptr);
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
