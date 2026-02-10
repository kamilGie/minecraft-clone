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
        if (enet_initialize() != 0) {
            LOG_ERROR("An error occurred while initializing ENet.");
        }
        atexit(enet_deinitialize);
        m_address.host = ENET_HOST_ANY;
        m_address.port = 6767;
        m_host = enet_host_create(&m_address, 32, 2, 0, 0);
        if (m_host == nullptr) {
            LOG_ERROR("An error occurred while initializing ENet.");
            exit(EXIT_FAILURE);
        }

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


            ENetEvent event;
            while (enet_host_service(m_host, &event,0) > 0) {
                switch (event.type) {
                    case ENET_EVENT_TYPE_CONNECT:
                        LOG_INFO("Connection established");
                        break;
                    case ENET_EVENT_TYPE_RECEIVE:
                        printf("get packet lenght %llu on chanel %u. Data: %s\n",
                               event.packet->dataLength,
                               event.channelID,
                               (char *) event.packet->data);

                        enet_packet_destroy(event.packet);
                        break;

                    case ENET_EVENT_TYPE_DISCONNECT:
                        printf("disconnected\n");
                        event.peer->data = NULL;
                        break;
                }
            }

            nextTickTime += std::chrono::duration_cast<std::chrono::steady_clock::duration>(TimePerTick);
            std::this_thread::sleep_until(nextTickTime);
        }
    }
}
