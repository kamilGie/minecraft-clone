#include "GameServer.h"

#include <boost/asio/post.hpp>

#include "Client/App/Source/Utils/PositionTo.h"
#include "Common/Ligth.h"
#include "Common/TerrainGenerator.h"
#include "Common/Log/Log.h"
#include "Common/World.h"
#include "Common/Utils/ChunkNeighbours.h"

namespace {
    constexpr int TPS = 20;
    constexpr std::chrono::duration<double> TimePerTick = std::chrono::duration<double>(1.0 / TPS);
}

namespace Mc::Server {
    GameServer::GameServer(std::unique_ptr<ServerSpecification> spec, std::stop_token st) : m_spec(std::move(spec)),
        m_st(std::move(st)), m_terrainGenerator(m_spec.get()->seed) {
        LOG_INFO("Server Init");
        m_networkChannel = m_spec->CreateServerChannel();
    }


    int distanceFromOriginChunkPis(ChunkPos chunkPos, ChunkPos origin) {
        int dx = origin.x - chunkPos.x;
        int dz = origin.z - chunkPos.z;
        return dx * dx + dz * dz;
    }


    void GameServer::Start() {
        LOG_INFO("Server started");
        auto nextTickTime = std::chrono::steady_clock::now();
        std::vector<Network::Packet> packets;
        while (!m_st.stop_requested()) {
            if (!m_generatedChunks.Empty()) {
                auto chunks = m_generatedChunks.PopAll();
                for (auto &chunk: chunks) {
                    m_chunkData[chunk->pos] = chunk;
                    propagadeLight(chunk->pos);
                    m_networkChannel->SendPacket(*chunk);
                }
            }
            if (!m_dirtyChunks.empty()) {
                for (auto pos: m_dirtyChunks) {
                    if (m_chunkData.contains(pos)) {
                        m_networkChannel->SendPacket(*m_chunkData[pos]);
                    }
                }
                m_dirtyChunks.clear();
            }

            m_networkChannel->ReceivePackets(packets);
            for (auto &packet: packets) {
                if (std::get_if<Network::Player>(&packet)) {
                    const auto newPos = std::get<Network::Player>(packet).position;
                    if (auto chunkPos = PositionToChunkPos(newPos); chunkPos != PositionToChunkPos(
                                                                        m_remotePlayers.position)) {
                        LOG_INFO("server: new chunk pos {}", std::get<Network::Player>(packet).position);
                        for (int i = -16; i < 16; i++) {
                            for (int j = -16; j < 16; j++) {
                                std::shared_ptr<ChunkData> chunk;
                                auto nChunkPos = ChunkPos{chunkPos.x + i, chunkPos.z + j};
                                if (m_remotePlayers.m_chunkGenerated.contains(nChunkPos)) {
                                    continue;
                                }
                                if (m_chunkData.contains(nChunkPos)) {
                                    chunk = m_chunkData.at(nChunkPos);
                                    m_networkChannel->SendPacket(*chunk);
                                } else {
                                    m_updateQueue.Push(nChunkPos, distanceFromOriginChunkPis(nChunkPos, chunkPos));
                                }
                            }
                        }
                    }
                    m_remotePlayers.position = newPos;
                }
            }


            if (!m_updateQueue.Empty() && m_activeThreadsCount < MAX_WORKER_THREADS) {
                auto chunkPos = m_updateQueue.Pop().pos;
                ++m_activeThreadsCount;
                m_remotePlayers.m_chunkGenerated.insert(chunkPos);
                boost::asio::post(m_backgroundPool, [&,chunkPos]() {
                    auto chunk = std::make_shared<ChunkData>();
                    chunk->pos = chunkPos;
                    m_terrainGenerator.FillChunk(*chunk);
                    m_generatedChunks.Push(std::move(chunk));
                    --m_activeThreadsCount;
                });
            }

            nextTickTime += std::chrono::duration_cast<std::chrono::steady_clock::duration>(TimePerTick);
            std::this_thread::sleep_until(nextTickTime);
        }
    }

    void GameServer::propagadeLight(ChunkPos chunkPos) {
        struct LightNode {
            int x, y, z;
        };
        auto globalX = chunkPos.x * CHUNK_WIDTH;
        auto globalZ = chunkPos.z * CHUNK_WIDTH;

        std::queue<LightNode> lightQueue;
        for (int y = 0; y < CHUNK_HEIGHT; ++y) {
            for (int i = 0; i < CHUNK_WIDTH; ++i) {
                // 1. LEFT (Sąsiad z lewej X-1 -> My X=0)
                if (m_chunkData.contains(LeftNeighbour(chunkPos)))
                {
                    auto light = m_chunkData[chunkPos]->GetLight(0, y, i);
                    auto neighbourLight = m_chunkData[LeftNeighbour(chunkPos)]->GetLight(CHUNK_WIDTH - 1, y, i);
                    if (light - 1 > neighbourLight) {
                        lightQueue.emplace(globalX, y, i + globalZ);
                    } else if (light < neighbourLight - 1) {
                        lightQueue.emplace(globalX - 1, y, i + globalZ);
                    }
                }

                if (m_chunkData.contains(RightNeighbour(chunkPos)))
                {
                    auto light = m_chunkData[chunkPos]->GetLight(CHUNK_WIDTH - 1, y, i);
                    auto neighbourLight = m_chunkData[RightNeighbour(chunkPos)]->GetLight(0, y, i);
                    if (light - 1 > neighbourLight) {
                        lightQueue.emplace(globalX + CHUNK_WIDTH - 1, y, i + globalZ);
                    } else if (light < neighbourLight - 1) {
                        lightQueue.emplace(globalX + CHUNK_WIDTH, y, i + globalZ);
                    }
                }


                if (m_chunkData.contains(FrontNeighbour(chunkPos)))
                {
                    auto light = m_chunkData[chunkPos]->GetLight(i, y, 0);
                    auto neighbourLight = m_chunkData[FrontNeighbour(chunkPos)]->GetLight(i, y, CHUNK_WIDTH - 1);
                    if (light - 1 > neighbourLight) {
                        lightQueue.emplace(globalX + i, y, globalZ);
                    } else if (light < neighbourLight - 1) {
                        lightQueue.emplace(globalX + i, y, globalZ - 1);
                    }
                }

                if (m_chunkData.contains(BackNeighbour(chunkPos)))
                {
                    auto light = m_chunkData[chunkPos]->GetLight(i, y, CHUNK_WIDTH - 1);
                    auto neighbourLight = m_chunkData[BackNeighbour(chunkPos)]->GetLight(i, y, 0);
                    if (light - 1 > neighbourLight) {
                        lightQueue.emplace(globalX + i, y, globalZ + CHUNK_WIDTH - 1);
                    } else if (light < neighbourLight - 1) {
                        lightQueue.emplace(globalX + i, y, globalZ + CHUNK_WIDTH);
                    }
                }
            }
        }
        LocalLightContext context{m_chunkData, chunkPos};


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
                    if (Block::TransparentBlocks.contains( context.GetBlockType(nx, ny, nz))) {
                        context.SetLight(nx, ny, nz, currentLight - 1);
                        lightQueue.emplace(nx, ny, nz);
                    }
                }
            }
        }
    }
}
