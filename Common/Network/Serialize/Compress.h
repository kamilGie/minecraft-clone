#pragma once
#include <vector>
#include <lz4.h>


namespace Mc::Network::Serialize {
    inline std::vector<uint8_t> Compress(const std::vector<uint8_t>& buffer) {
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
    };

    inline std::vector<uint8_t> Decompress(uint8_t* buffer,size_t size) {

        int originalSize;
        std::memcpy(&originalSize, buffer, sizeof(int));

        std::vector<uint8_t> data(originalSize);

        int result = LZ4_decompress_safe(
            reinterpret_cast<const char*>(buffer + sizeof(int)),
            reinterpret_cast<char*>(data.data()),
            static_cast<int>(size - sizeof(int)),
            originalSize
        );

        if (result < 0) {
            LOG_ERROR("decompression failed");
            return {};
        }

        return data;
    }
}
