#include "ServerWorld.h"

#include <boost/asio/post.hpp>

#include "GameServer.h"
#include "Common/Ligth.h"
#include "Common/Utils/ChunkNeighbours.h"
#include "Common/Network/NetworkChannel.h"
#include "Common/Utils/Timer.h"

namespace {
    int distanceFromOriginChunkPis(Mc::ChunkPos chunkPos, Mc::ChunkPos origin) {
        int dx = origin.x - chunkPos.x;
        int dz = origin.z - chunkPos.z;
        return dx * dx + dz * dz;
    }
}

namespace Mc {
    Server::ServerWorld::ServerWorld(int seed) : m_terrainGenerator(seed) {
        updateThread = std::jthread([&] {
            while (true) {
                updateMap();
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
        });
    }

    void Server::ServerWorld::updateMap() {
        if (!m_generatedChunks.Empty()) {
            auto chunks = m_generatedChunks.PopAll();
            for (auto &chunk: chunks) {
                ChunkPos myPos = chunk->pos;
                m_chunksData[myPos] = std::move(chunk);
                int myNeighboursCount{0};

                for (int dx = -1; dx <= 1; dx++) {
                    for (int dz = -1; dz <= 1; dz++) {
                        if (dx == 0 && dz == 0) continue;
                        const auto nChunkPos = ChunkPos{myPos.x + dx, myPos.z + dz};
                        if (m_chunksData.contains(nChunkPos)) {
                            m_neighboursCount.at(nChunkPos)++;
                            myNeighboursCount++;
                            if (m_neighboursCount.at(nChunkPos) == 8) {
                                m_decorateQueue.insert(nChunkPos);
                            }
                        }
                    }
                }
                m_neighboursCount[myPos] = myNeighboursCount;
                if (myNeighboursCount == 8) {
                    m_decorateQueue.insert(myPos);
                }
            }
        }

        if (!m_decorateQueue.empty()) {
            for (auto chunkPos: m_decorateQueue) {
                auto ctx = LocalChunkContext{m_chunksData, chunkPos};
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
                                m_propagateQueue.insert(nChunkPos);
                            }
                        }
                    }
                }
                m_neighboursDecoratedCount[chunkPos] = myNeighboursCount;
                if (myNeighboursCount == 8) {
                    m_propagateQueue.insert(chunkPos);
                }
            }
            m_decorateQueue.clear();
        }

        if (!m_propagateQueue.empty()) {
            for (auto chunkPos: m_propagateQueue) {
                auto ctx = LocalChunkContext{m_chunksData, chunkPos};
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
            m_propagateQueue.clear();
        }

        if (!m_DoneQueue.empty()) {
            for (auto chunkPos: m_DoneQueue) {
                m_completedChunks.insert(chunkPos);
            }
            m_DoneQueue.clear();
        }

        if (!m_updateQueue.Empty() && m_activeThreadsCount < MAX_WORKER_THREADS) {
            auto chunkPos = m_updateQueue.Pop().pos;
            std::vector<ChunkPos> chunksPoses;
            ++m_activeThreadsCount;
            boost::asio::post(m_backgroundPool, [&,chunkPos]() {
                auto chunk = std::make_shared<ChunkData>();
                chunk->pos = chunkPos;
                m_terrainGenerator.FillChunk(*chunk);
                m_generatedChunks.Push(std::move(chunk));
                --m_activeThreadsCount;
            });
        }
    }

    void Server::ServerWorld::PlayerChunkStreaming(RemotePlayer &remotePlayer) {
        auto chunkPos = PositionToChunkPos(remotePlayer.position);
        for (int i = -16; i < 16; i++) {
            for (int j = -16; j < 16; j++) {
                std::shared_ptr<ChunkData> chunk;
                auto nChunkPos = ChunkPos{chunkPos.x + i, chunkPos.z + j};
                if (!m_pendingChunkData.contains(nChunkPos)) {
                    m_pendingChunkData.insert(nChunkPos);
                    m_updateQueue.Push(nChunkPos, distanceFromOriginChunkPis(nChunkPos, chunkPos));
                } else if (!remotePlayer.chunksLoaded.contains(nChunkPos) && m_completedChunks.contains(nChunkPos)) {
                    for (auto &listener: m_listeners) {
                        listener->OnChunkLoaded(nChunkPos, remotePlayer.playerId);
                    }
                }
            }
        }
    }

    void Server::ServerWorld::propagadeLight(ChunkPos chunkPos) {
        Utils::Timer timer{"propagade Light"};
        struct LightNode {
            int x, y, z;
        };
        auto globalX = chunkPos.x * CHUNK_WIDTH;
        auto globalZ = chunkPos.z * CHUNK_WIDTH;

        std::queue<LightNode> lightQueue;
        for (int y = 0; y < CHUNK_HEIGHT; ++y) {
            for (int i = 0; i < CHUNK_WIDTH; ++i) {
                // 1. LEFT (Sąsiad z lewej X-1 -> My X=0)
                if (m_chunksData.contains(LeftNeighbour(chunkPos))) {
                    auto light = m_chunksData[chunkPos]->GetLight(0, y, i);
                    auto neighbourLight = m_chunksData[LeftNeighbour(chunkPos)]->GetLight(CHUNK_WIDTH - 1, y, i);
                    if (light - 1 > neighbourLight) {
                        lightQueue.emplace(globalX, y, i + globalZ);
                    } else if (light < neighbourLight - 1) {
                        lightQueue.emplace(globalX - 1, y, i + globalZ);
                    }
                }

                if (m_chunksData.contains(RightNeighbour(chunkPos))) {
                    auto light = m_chunksData[chunkPos]->GetLight(CHUNK_WIDTH - 1, y, i);
                    auto neighbourLight = m_chunksData[RightNeighbour(chunkPos)]->GetLight(0, y, i);
                    if (light - 1 > neighbourLight) {
                        lightQueue.emplace(globalX + CHUNK_WIDTH - 1, y, i + globalZ);
                    } else if (light < neighbourLight - 1) {
                        lightQueue.emplace(globalX + CHUNK_WIDTH, y, i + globalZ);
                    }
                }


                if (m_chunksData.contains(FrontNeighbour(chunkPos))) {
                    auto light = m_chunksData[chunkPos]->GetLight(i, y, 0);
                    auto neighbourLight = m_chunksData[FrontNeighbour(chunkPos)]->GetLight(i, y, CHUNK_WIDTH - 1);
                    if (light - 1 > neighbourLight) {
                        lightQueue.emplace(globalX + i, y, globalZ);
                    } else if (light < neighbourLight - 1) {
                        lightQueue.emplace(globalX + i, y, globalZ - 1);
                    }
                }

                if (m_chunksData.contains(BackNeighbour(chunkPos))) {
                    auto light = m_chunksData[chunkPos]->GetLight(i, y, CHUNK_WIDTH - 1);
                    auto neighbourLight = m_chunksData[BackNeighbour(chunkPos)]->GetLight(i, y, 0);
                    if (light - 1 > neighbourLight) {
                        lightQueue.emplace(globalX + i, y, globalZ + CHUNK_WIDTH - 1);
                    } else if (light < neighbourLight - 1) {
                        lightQueue.emplace(globalX + i, y, globalZ + CHUNK_WIDTH);
                    }
                }
            }
        }
        LocalChunkContext context{m_chunksData, chunkPos};


        while (!lightQueue.empty()) {
            auto [xl, yl, zl] = lightQueue.front();
            lightQueue.pop();

            uint8_t currentLight = context.GetLight(xl, yl, zl);
            if (currentLight <= 1) continue;
            m_dirtyChunks.insert(PositionToChunkPos({xl, yl, zl}));


            struct Offset {
                int dx, dy, dz;
            };
            const Offset neighbors[] = {
                {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}
            };
            for (const auto &offset: neighbors) {
                int nx = xl + offset.dx;
                int ny = yl + offset.dy;
                int nz = zl + offset.dz;

                if (ny < 0 || ny >= CHUNK_HEIGHT) continue;

                if (uint8_t neighborLight = context.GetLight(nx, ny, nz); neighborLight < currentLight - 1) {
                    m_dirtyChunks.insert(PositionToChunkPos({nx, ny, nz}));
                    if (Block::IsTransparent(context.GetBlockType(nx, ny, nz))) {
                        context.SetLight(nx, ny, nz, currentLight - 1);
                        lightQueue.emplace(nx, ny, nz);
                    }
                }
            }
        }
    }
}
