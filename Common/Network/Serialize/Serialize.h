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
    T ReadValue(uint8_t*& p) {
        T value;
        std::memcpy(&value, p, sizeof(T));
        p += sizeof(T);
        return value;
    }

    template<typename T>
    std::vector<uint8_t> Serialize(const T &data) {
        static_assert(std::is_trivially_copyable_v<T>, "T must be a simple POD type");
        const uint8_t* begin = reinterpret_cast<const uint8_t *>(&data);
        return std::vector(begin, begin + sizeof(T));
    }

    template<typename T>
    T Deserialize(uint8_t* data , size_t packetSize) {
        static_assert(std::is_trivially_copyable_v<T>, "T must be a simple POD type");
        assert(packetSize >= sizeof(T));
        return ReadValue<T>(data);
    }

}
