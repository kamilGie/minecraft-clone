#pragma once

#include "NetworkTypes.h"
#include "Common/Log/Log.h"
#include "Common/Utils/AsyncQueue.h"
#include <enet.h>

namespace Mc::Network {
    class NetworkChannel {
    public:
        virtual ~NetworkChannel() = default;

        virtual void SendPacket(const Packet &packet,uint8_t senderToId=SERVER_ID) =0;

        virtual void ReceivePackets(std::vector<IncomingPacket> &outPackets) = 0;
    };

    class LocalNetworkChannel : public NetworkChannel {
        std::shared_ptr<AsyncQueue<Packet> > m_sendQueue;
        std::shared_ptr<AsyncQueue<Packet> > m_receiveQueue;

    public:
        LocalNetworkChannel(std::shared_ptr<AsyncQueue<Packet> > sendQueue,
                            std::shared_ptr<AsyncQueue<Packet> > receiveQueue) : m_sendQueue(sendQueue),
            m_receiveQueue(receiveQueue) {
        };

        void SendPacket(const Packet &packet,uint8_t senderToId=SERVER_ID) override {
            m_sendQueue->Push(packet);
        }

        void ReceivePackets(std::vector<IncomingPacket> &outPackets) override {
            auto rawPackets = m_receiveQueue->PopAll();

            outPackets.clear();
            outPackets.reserve(rawPackets.size());

            for (auto &rawPacket: rawPackets) {
                IncomingPacket envelope;
                envelope.packet = std::move(rawPacket);
                envelope.senderId = SINGLE_PLAYER_ID;

                outPackets.push_back(std::move(envelope));
            }
        }
    };

    class RemoteClientNetworkChannel : public NetworkChannel {
        ENetHost *m_host{};
        ENetAddress m_address{};
        ENetPeer *m_peer{};

    public:
        RemoteClientNetworkChannel() {
            if (enet_initialize()) {
                LOG_ERROR("Failed to initialize");
                exit(EXIT_FAILURE);
            }
            m_host = enet_host_create(NULL, 1, 2, 0, 0);
            if (!m_host) {
                LOG_ERROR("Nie udało się zainicjować hosta klienta");
                return;
            }

            enet_address_set_host(&m_address, "127.0.0.1");
            m_address.port = 6767;

            m_peer = enet_host_connect(m_host, &m_address, 2, 0);
            if (m_peer == nullptr) {
                LOG_ERROR("Brak wolnych slotów na połączenie");
                return;
            }

            LOG_INFO("Czekam na serwer...");

            bool connected = false;
            while (!connected) {
                ENetEvent event;
                if (enet_host_service(m_host, &event, 500) > 0) {
                    if (event.type == ENET_EVENT_TYPE_CONNECT) {
                        LOG_INFO("client connected to the server");
                        connected = true;
                    } else if (event.type == ENET_EVENT_TYPE_DISCONNECT) {
                        LOG_ERROR("server disconnected");
                        m_peer = enet_host_connect(m_host, &m_address, 2, 0);
                    }
                } else {
                    LOG_INFO("waiting for connection");
                }
            }
        }

        void SendPacket(const Packet &packet,uint8_t senderToId=SERVER_ID) override {
            if (auto pos = std::get_if<Player>(&packet)) {
                ENetPacket *packet = enet_packet_create(&pos->position, sizeof(pos->position), 0);
                enet_peer_send(m_peer, 0, packet);
                enet_host_flush(m_host);
            }else if (auto block = std::get_if<BlockChange>(&packet)) {
                    ENetPacket *packet = enet_packet_create(block, sizeof(*block), ENET_PACKET_FLAG_RELIABLE);
                    enet_peer_send(m_peer, 1, packet);
                    enet_host_flush(m_host);
            }
        }

        void ReceivePackets(std::vector<IncomingPacket> &outPackets) override {
            outPackets.clear();
            ENetEvent event;
            while (enet_host_service(m_host, &event, 0) > 0) {
                switch (event.type) {
                    case ENET_EVENT_TYPE_RECEIVE: {
                        LOG_INFO("get packet lenght {} on chanel {}. Data Chunk: \n",
                                 event.packet->dataLength,
                                 event.channelID);
                        if (event.packet->dataLength > 10000) {
                            const auto newChunk = reinterpret_cast<ChunkData*>(event.packet->data);
                            outPackets.emplace_back(*newChunk);
                        }else {
                            const auto  blockChange =  reinterpret_cast<BlockChange*>(event.packet->data);
                            outPackets.emplace_back(*blockChange);
                        }
                        enet_packet_destroy(event.packet);
                        break;
                    }
                }
            }
        }
    };


    class RemoteServerNetworkChannel : public NetworkChannel {
        ENetAddress m_address{};
        ENetHost *m_host;

    public:
        RemoteServerNetworkChannel() {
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
        }

    private:
        void BrodcastToAll(ENetPacket *packet) {
            for (size_t i = 0; i < m_host->peerCount; i++) {
                ENetPeer *cuuPeer = &m_host->peers[i];

                if (cuuPeer->state != ENET_PEER_STATE_CONNECTED) {
                    continue;
                }
                enet_peer_send(cuuPeer, 0, packet);
            }
        }

    public:
        void SendPacket(const Packet &packet,uint8_t senderToId=SERVER_ID) override {
            if (auto chunkData = std::get_if<ChunkData>(&packet)) {
                ENetPacket *packet = enet_packet_create(chunkData, sizeof(*chunkData), 0);
                if (senderToId==SERVER_ID) {
                    BrodcastToAll(packet);
                }else {
                    enet_peer_send(&m_host->peers[senderToId] , 0, packet);
                }
                enet_host_flush(m_host);
            }

            if (auto chunkData = std::get_if<BlockChange>(&packet)) {
                ENetPacket *packet = enet_packet_create(chunkData, sizeof(*chunkData), ENET_PACKET_FLAG_RELIABLE);
                if (senderToId==SERVER_ID) {
                    BrodcastToAll(packet);
                }else {
                    enet_peer_send(&m_host->peers[senderToId] , 1, packet);
                }
                enet_host_flush(m_host);
            }
        }

        void ReceivePackets(std::vector<IncomingPacket> &outPackets) override {
            outPackets.clear();
            ENetEvent event;
            while (enet_host_service(m_host, &event, 0) > 0) {
                switch (event.type) {
                    case ENET_EVENT_TYPE_CONNECT:
                        outPackets.emplace_back(IncomingPacket{Packet{NetworkEvents::PlayerConnected},static_cast<uint8_t>(event.peer->incomingPeerID)});
                        LOG_INFO("Connection established");
                        break;
                    case ENET_EVENT_TYPE_RECEIVE: {
                        LOG_INFO("get packet lenght {} on chanel {}. Data\n",
                                 event.packet->dataLength,
                                 event.channelID );
                        if (event.packet->dataLength == 16) {
                            const auto newPos = *reinterpret_cast<BlockChange *>(event.packet->data);
                            outPackets.emplace_back(BlockChange{newPos}, event.peer->incomingPeerID);
                        }else {
                            const auto newPos = *reinterpret_cast<glm::vec3 *>(event.packet->data);
                            outPackets.emplace_back(Player{newPos}, event.peer->incomingPeerID);
                        }
                        enet_packet_destroy(event.packet);
                        break;
                    }
                    case ENET_EVENT_TYPE_DISCONNECT:
                        outPackets.emplace_back(IncomingPacket{Packet{NetworkEvents::PlayerDisconnected},static_cast<uint8_t>(event.peer->incomingPeerID)});
                        printf("disconnected\n");
                        break;
                }
            }
        }
    };
};
