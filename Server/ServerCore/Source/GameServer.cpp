#include "GameServer.h"

#include <boost/asio/post.hpp>

#include "Client/App/Source/Utils/PositionTo.h"
#include "Common/TerrainGenerator.h"
#include "Common/Log/Log.h"
#include "Common/World.h"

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


    int distanceFromOriginChunkPis(ChunkPos chunkPos , ChunkPos origin) {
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
                for (auto &chunk : chunks) {
                    m_networkChannel->SendPacket(*chunk);
                    m_chunkData[chunk->pos] =  std::move(chunk);
                }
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
                                    m_updateQueue.Push(nChunkPos,distanceFromOriginChunkPis(nChunkPos,chunkPos));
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
}
