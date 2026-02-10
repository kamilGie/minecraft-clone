#include "ChunkOffsetIt.h"

#include <algorithm>
#include <ranges>

#include "ClientWorld.h"

namespace Mc {
    ChunkOffsetIt::ChunkOffsetIt(const int renderDistance) {
        updateRenderDistance(renderDistance);
    }

    void ChunkOffsetIt::updateRenderDistance(const int renderDist) {
        m_offsets.clear();
        const auto r = std::views::iota(-renderDist, renderDist + 1);
        for (const auto dx : r) {
            for (const auto dz: r) {
                m_offsets.push_back({dx, dz});
            }
        }
        std::ranges::sort(m_offsets, std::less{}, [](const ChunkPos &p) {
            return static_cast<float>(std::max(std::abs(p.x), std::abs(p.z)));
        });
    }
}
