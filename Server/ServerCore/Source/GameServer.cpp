#include "GameServer.h"

#include <boost/asio/post.hpp>

#include "Common/Utils/PositionTo.h"
#include "Common/Ligth.h"
#include "Common/Log/Log.h"
#include "Common/World/World.h"
#include "World/NetworkWorldListener.h"
#include <enet.h>
#include <thread>

namespace {
    constexpr int TPS = 20;
    constexpr std::chrono::duration<double> TimePerTick = std::chrono::duration<double>(1.0 / TPS);
}

namespace Mc::Server {
    GameServer::GameServer(std::unique_ptr<ServerSpecification> spec, std::stop_token st) : m_spec(std::move(spec)),
        m_st(std::move(st)), m_world(m_spec.get()->seed) {
        LOG_INFO("Server Init");
        m_networkChannel = m_spec->CreateServerChannel();
        m_world.AddListener<NetworkWorldListener>(m_networkChannel.get(), &m_remotePlayers);
    }


    void GameServer::Start() {
        LOG_INFO("Server started");
        auto nextTickTime = std::chrono::steady_clock::now();
        std::vector<Network::Packet> packets;
        while (!m_st.stop_requested()) {
            m_world.update();


            m_networkChannel->ReceivePackets(packets);
            for (auto &packet: packets) {
                if (std::get_if<Network::Player>(&packet)) {
                    const auto newPos = std::get<Network::Player>(packet).position;
                    if (auto chunkPos = PositionToChunkPos(newPos); chunkPos != PositionToChunkPos(
                                                                        m_remotePlayers.position)) {
                        LOG_INFO("server: new chunk pos {}", std::get<Network::Player>(packet).position);
                        m_world.PlayerChunkStreaming(chunkPos, m_remotePlayers);
                    }
                    m_remotePlayers.position = newPos;
                } else if (auto blockChange = std::get_if<BlockChange>(&packet)) {
                    m_world.SetBlockType(blockChange->pos, blockChange->newType);
                }
            }



            nextTickTime += std::chrono::duration_cast<std::chrono::steady_clock::duration>(TimePerTick);
            std::this_thread::sleep_until(nextTickTime);
        }
    }
}
