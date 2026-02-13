#include "RemoteNetworkChannel.h"
#include "SerializeChunk.h"

namespace {
    enum class ChannelType : uint8_t {
        LIGHT_RELIABLE,
        LIGHT_NON_RELIABLE,
        HEAVY_RELIABLE
    };
}

namespace Mc::Network {
    RemoteClientNetworkChannel::RemoteClientNetworkChannel() {
        if (enet_initialize()) {
            LOG_ERROR("Failed to initialize");
            exit(EXIT_FAILURE);
        }

        m_host = enet_host_create(NULL, 1, 3, 0, 0);
        if (!m_host) {
            LOG_ERROR("cant init client host");
            return;
        }

        enet_address_set_host(&m_address, "127.0.0.1");
        m_address.port = 6767;

        m_peer = enet_host_connect(m_host, &m_address, 3, 0);
        if (m_peer == nullptr) {
            LOG_ERROR("no available slots for client");
            return;
        }

        LOG_INFO("connecting");

        ENetEvent event;
        if (enet_host_service(m_host, &event, 500) > 0) {
            if (event.type == ENET_EVENT_TYPE_CONNECT) {
                LOG_INFO("client connected to the server");
            } else if (event.type == ENET_EVENT_TYPE_DISCONNECT) {
                LOG_ERROR("server disconnected");
                m_peer = enet_host_connect(m_host, &m_address, 2, 0);
            }
        } else {
            LOG_ERROR("server not found");
            exit(EXIT_FAILURE);
        }
    }

    void RemoteClientNetworkChannel::SendPacket(const Packet &packet, uint8_t targetId) {
        if (auto player = std::get_if<Player>(&packet)) {
            ENetPacket *packet = enet_packet_create(player, sizeof(*player), 0);
            enet_peer_send(m_peer, std::to_underlying(ChannelType::LIGHT_NON_RELIABLE), packet);
            enet_host_flush(m_host);
        } else if (auto block = std::get_if<BlockChange>(&packet)) {
            ENetPacket *packet = enet_packet_create(block, sizeof(*block), ENET_PACKET_FLAG_RELIABLE);
            enet_peer_send(m_peer, std::to_underlying(ChannelType::LIGHT_RELIABLE), packet);
            enet_host_flush(m_host);
        }
    }

    void RemoteClientNetworkChannel::ReceivePackets(std::vector<IncomingPacket> &outPackets) {
        outPackets.clear();
        ENetEvent event;
        while (enet_host_service(m_host, &event, 0) > 0) {
            switch (event.type) {
                case ENET_EVENT_TYPE_RECEIVE: {
                    if (event.channelID == std::to_underlying(ChannelType::HEAVY_RELIABLE)) {
                        outPackets.emplace_back(Serialize::DeserializeChunk(event.packet->data, event.packet->dataLength));
                    } else {
                        LOG_INFO("get packet length {} on chanel {}. Data block change: \n", event.packet->dataLength,
                                 event.channelID);
                        const auto blockChange = reinterpret_cast<BlockChange *>(event.packet->data);
                        outPackets.emplace_back(*blockChange);
                    }
                    enet_packet_destroy(event.packet);
                    break;
                }
            }
        }
    }

    RemoteServerNetworkChannel::RemoteServerNetworkChannel() {
        if (enet_initialize() != 0) {
            LOG_ERROR("An error occurred while initializing ENet.");
        }
        atexit(enet_deinitialize);
        m_address.host = ENET_HOST_ANY;
        m_address.port = 6767;
        m_host = enet_host_create(&m_address, 32, 3, 0, 0);
        if (m_host == nullptr) {
            LOG_ERROR("An error occurred while initializing ENet.");
            exit(EXIT_FAILURE);
        }
    }

    void RemoteServerNetworkChannel::BrodcastToAll(ENetPacket *packet) const {
        for (size_t i = 0; i < m_host->peerCount; i++) {
            ENetPeer *cuuPeer = &m_host->peers[i];

            if (cuuPeer->state != ENET_PEER_STATE_CONNECTED) {
                continue;
            }
            enet_peer_send(cuuPeer, 0, packet);
        }
    }

    void RemoteServerNetworkChannel::SendPacket(const Packet &packet, uint8_t targetId) {
        if (auto chunkData = std::get_if<ChunkColumn>(&packet)) {
            std::vector<uint8_t> buffer = Serialize::SerializeChunk(*chunkData);;
            ENetPacket *packet = enet_packet_create(buffer.data(), buffer.size(), ENET_PACKET_FLAG_RELIABLE);
            enet_peer_send(&m_host->peers[targetId], std::to_underlying(ChannelType::HEAVY_RELIABLE), packet);
        } else if (auto blockChange = std::get_if<BlockChange>(&packet)) {
            ENetPacket *packet = enet_packet_create(blockChange, sizeof(*blockChange), ENET_PACKET_FLAG_RELIABLE);
            for (size_t i = 0; i < m_host->peerCount; i++) {
                ENetPeer *cuuPeer = &m_host->peers[i];
                if (cuuPeer->state == ENET_PEER_STATE_CONNECTED) {
                    enet_peer_send(cuuPeer, std::to_underlying(ChannelType::LIGHT_RELIABLE), packet);
                    LOG_INFO("send block packet {} on chanel {}", packet->dataLength, targetId);
                    enet_host_flush(m_host);
                }
            }
        }
    }

    void RemoteServerNetworkChannel::ReceivePackets(std::vector<IncomingPacket> &outPackets) {
        outPackets.clear();
        ENetEvent event;
        while (enet_host_service(m_host, &event, 0) > 0) {
            switch (event.type) {
                case ENET_EVENT_TYPE_CONNECT:
                    outPackets.emplace_back(IncomingPacket{
                        Packet{NetworkEvents::PlayerConnected}, static_cast<uint8_t>(event.peer->incomingPeerID)
                    });
                    LOG_INFO("Connection established");
                    break;
                case ENET_EVENT_TYPE_RECEIVE: {
                    if (event.packet->dataLength == 16) {
                        const auto newPos = *reinterpret_cast<BlockChange *>(event.packet->data);
                        outPackets.emplace_back(BlockChange{newPos}, event.peer->incomingPeerID);
                        LOG_INFO("get packet block chagne {} on chanel {}. Data\n", event.packet->dataLength,
                                 event.channelID);
                    } else {
                        const auto newPos = *reinterpret_cast<Player *>(event.packet->data);
                        outPackets.emplace_back(Player{newPos}, event.peer->incomingPeerID);
                    }
                    enet_packet_destroy(event.packet);
                    break;
                }
                case ENET_EVENT_TYPE_DISCONNECT:
                    outPackets.emplace_back(IncomingPacket{
                        Packet{NetworkEvents::PlayerDisconnected}, static_cast<uint8_t>(event.peer->incomingPeerID)
                    });
                    printf("disconnected\n");
                    break;
            }
        }
    }
}
