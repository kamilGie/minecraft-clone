#pragma once
#include <vector>

namespace Mc::Network::Serialize {
    using PacketBuffer = std::vector<uint8_t>;

    template<typename T>
    void AppendValue(PacketBuffer &buffer, T value) {
        auto p = reinterpret_cast<uint8_t *>(&value);
        buffer.insert(buffer.end(), p, p + sizeof(T));
    }

    template<typename T>
    T ReadValue(const uint8_t*& p) {
        T value;
        std::memcpy(&value, p, sizeof(T));
        p += sizeof(T);
        return value;
    }
}
