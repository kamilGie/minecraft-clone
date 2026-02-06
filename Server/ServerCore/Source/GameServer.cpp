#include "GameServer.h"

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

    void GameServer::Start() {
        LOG_INFO("Server started");
        auto nextTickTime = std::chrono::steady_clock::now();
        std::vector<Network::Packet> packets;
        while (!m_st.stop_requested()) {
            m_networkChannel->ReceivePackets(packets);
            for (auto &packet: packets) {
                if (std::get_if<Network::Player>(&packet)) {
                    const auto newPos = std::get<Network::Player>(packet).position;
                    if (PositionToChunkPos(newPos) != PositionToChunkPos(m_remotePlayers.position)) {
                        LOG_INFO("server: new chunk pos {}", std::get<Network::Player>(packet).position);
                        auto chunk = std::make_shared<ChunkData>();
                        chunk->pos = PositionToChunkPos(newPos);
                        m_terrainGenerator.FillChunk(*chunk);
                        m_networkChannel->SendPacket(std::move(chunk));
                    }
                    m_remotePlayers.position = newPos;
                }
            }

            nextTickTime += std::chrono::duration_cast<std::chrono::steady_clock::duration>(TimePerTick);
            std::this_thread::sleep_until(nextTickTime);
        }
    }
}
