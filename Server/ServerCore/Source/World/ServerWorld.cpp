#include "ServerWorld.h"

#include "GameServer.h"
#include "Common/Ligth.h"

namespace {
    int distanceFromOriginChunkPis(Mc::ChunkPos chunkPos, Mc::ChunkPos origin) {
        int dx = origin.x - chunkPos.x;
        int dz = origin.z - chunkPos.z;
        return dx * dx + dz * dz;
    }
}

namespace Mc {
    Server::ServerWorld::ServerWorld(int seed) : m_terrainGenerator(seed) {
    }

    ChunkSet Server::ServerWorld::GenerateChunks(ChunkSet chunkToGenerate) {
        m_DoneQueue.clear();
        for (auto chunkPos: chunkToGenerate) {
            GenerateChunk(chunkPos);
        }

        return m_DoneQueue;
    }

    void Server::ServerWorld::Update(const std::array<std::shared_ptr<RemotePlayer>, 32> &remotePlayers) {
        if (m_generateTask.valid() && m_generateTask.wait_for(std::chrono::seconds{0}) == std::future_status::ready) {
            for (auto chunkPos: m_generateTask.get()) {
                m_chunksData[chunkPos] = std::move(m_generateBufferChunkMap[chunkPos]);
                m_generateBufferChunkMap.erase(chunkPos);
            }
            assert( std::ranges::none_of(m_generateBufferChunkMap,[&](const auto &pair) { return m_chunksData.contains(pair. first); }));
        }


        UniquePriorityQueue updateQueue;
        for (auto remotePlayer: remotePlayers) {
            if (!remotePlayer) continue;
            auto chunkPos = PositionToChunkPos(remotePlayer->position);
            for (int i = -16; i < 16; i++) {
                for (int j = -16; j < 16; j++) {
                    std::shared_ptr<ChunkColumn> chunk;
                    auto nChunkPos = ChunkPos{chunkPos.x + i, chunkPos.z + j};
                    if (!m_pendingChunkData.contains(nChunkPos)) {
                        updateQueue.Push(nChunkPos, distanceFromOriginChunkPis(nChunkPos, chunkPos));
                    } else if (!remotePlayer->chunksLoaded.contains(nChunkPos) && m_chunksData.contains(nChunkPos)) {
                        for (auto &listener: m_listeners) {
                            listener->OnChunkLoaded(nChunkPos, remotePlayer->playerId);
                        }
                    }
                }
            }
        }
        if (!updateQueue.Empty() && !m_generateTask.valid()) {
            ChunkSet chunksToGenerate{};
            constexpr uint8_t maxChunkToGeneratePerTick = 6;
            while (!updateQueue.Empty() && maxChunkToGeneratePerTick > chunksToGenerate.size()) {
                auto chunkPos = updateQueue.Pop().pos;
                m_pendingChunkData.insert(chunkPos);
                chunksToGenerate.insert(chunkPos);
            }
            m_generateTask = std::async(std::launch::async, [chunksToGenerate,this]() {
                return GenerateChunks(chunksToGenerate);
            });
        }
    }

    void Server::ServerWorld::DecorateChunk(ChunkPos chunkPos) {
        auto ctx = LocalChunkContext{m_generateBufferChunkMap, chunkPos};
        m_terrainGenerator.DecorateChunk(ctx);
        m_DecoratedChunks.insert(chunkPos);

        int myNeighboursCount{0};
        for (int dx = -1; dx <= 1; dx++) {
            for (int dz = -1; dz <= 1; dz++) {
                if (dx == 0 && dz == 0) continue;
                const auto nChunkPos = ChunkPos{chunkPos.x + dx, chunkPos.z + dz};
                if (m_DecoratedChunks.contains(nChunkPos)) {
                    m_neighboursDecoratedCount.at(nChunkPos)++;
                    myNeighboursCount++;
                    if (m_neighboursDecoratedCount.at(nChunkPos) == 8) {
                        PropagateChunk(nChunkPos);
                    }
                }
            }
        }
        m_neighboursDecoratedCount[chunkPos] = myNeighboursCount;
        if (myNeighboursCount == 8) {
            PropagateChunk(chunkPos);
        }
    }

    void Server::ServerWorld::PropagateChunk(const ChunkPos chunkPos) {
        auto ctx = LocalChunkContext{m_generateBufferChunkMap, chunkPos};
        m_terrainGenerator.PropagadeLightChunk(ctx);

        int myNeighboursCount{0};
        for (int dx = -1; dx <= 1; dx++) {
            for (int dz = -1; dz <= 1; dz++) {
                if (dx == 0 && dz == 0) continue;
                const auto nChunkPos = ChunkPos{chunkPos.x + dx, chunkPos.z + dz};
                if (m_neighboursPropagatedCount.contains(nChunkPos)) {
                    m_neighboursPropagatedCount.at(nChunkPos)++;
                    myNeighboursCount++;
                    if (m_neighboursPropagatedCount.at(nChunkPos) == 8) {
                        m_DoneQueue.insert(nChunkPos);
                    }
                }
            }
        }
        m_neighboursPropagatedCount[chunkPos] = myNeighboursCount;
        if (myNeighboursCount == 8) {
            m_DoneQueue.insert(chunkPos);
        }
    }

    void Server::ServerWorld::GenerateChunk(ChunkPos chunkPos) {
        m_generateBufferChunkMap[chunkPos] = std::make_shared<ChunkColumn>();
        m_generateBufferChunkMap[chunkPos]->pos = chunkPos;
        m_terrainGenerator.FillChunk(*m_generateBufferChunkMap[chunkPos]);

        int myNeighboursCount{0};
        for (int dx = -1; dx <= 1; dx++) {
            for (int dz = -1; dz <= 1; dz++) {
                if (dx == 0 && dz == 0) continue;
                const auto nChunkPos = ChunkPos{chunkPos.x + dx, chunkPos.z + dz};
                if (m_generateBufferChunkMap.contains(nChunkPos)) {
                    m_neighboursCount.at(nChunkPos)++;
                    myNeighboursCount++;
                    if (m_neighboursCount.at(nChunkPos) == 8) {
                        DecorateChunk(nChunkPos);
                    }
                }
            }
        }
        m_neighboursCount[chunkPos] = myNeighboursCount;
        if (myNeighboursCount == 8) {
            DecorateChunk(chunkPos);
        }
    }
}
