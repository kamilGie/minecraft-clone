#pragma once
#include <vector>
#include "Common/World/ChunkColumn.h"

namespace Mc {
    class ChunkOffsetIt {
    public:
        explicit ChunkOffsetIt(int renderDistance);

        auto begin() const { return m_offsets.begin(); }
        auto end() const   { return m_offsets.end(); }
        [[nodiscard]] bool empty() const { return m_offsets.empty(); }

        void updateRenderDistance(int);
    private:
        std::vector<ChunkPos> m_offsets;
    };
}
