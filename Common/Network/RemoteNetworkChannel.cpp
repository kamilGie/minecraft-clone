#include "RemoteNetworkChannel.h"

#include "Serialize/SerializeChunk.h"

namespace {
    enum class ChannelType : uint8_t {
        LIGHT_RELIABLE,
        LIGHT_NON_RELIABLE,
        HEAVY_RELIABLE
    };

    template<typename T, typename Variant>
    struct IndexOf;

    template<typename T, typename... Ts>
    struct IndexOf<T, std::variant<Ts...> > {
        static constexpr size_t value = []() {
            static constexpr bool exists = (std::is_same_v<T, Ts> || ...);
            static_assert(exists, "type do not exist in variant!");

            size_t index = 0;
            bool found = false;

            (..., (std::is_same_v<T, Ts>
                       ? (void) (found = true)
                       : (found ? void() : (void) index++)
            ));

            return index;
        }();
    };

    template<typename T, typename Variant>
    constexpr size_t IndexOf_v = IndexOf<T, Variant>::value;

    constexpr std::array<ChannelType, std::variant_size_v<Mc::Network::Packet> > ChannelLookup = [] {
        std::array<ChannelType, std::variant_size_v<Mc::Network::Packet> > lookup{};
        lookup.fill(ChannelType::LIGHT_RELIABLE);

        lookup[IndexOf_v<Mc::Network::Player, Mc::Network::Packet>] = ChannelType::LIGHT_NON_RELIABLE;
        lookup[IndexOf_v<Mc::ChunkColumn, Mc::Network::Packet>] = ChannelType::HEAVY_RELIABLE;


        return lookup;
    }();

    template<class Variant, size_t... I>
    consteval auto MakeDeserializableTable(std::index_sequence<I...>) {
        return std::array{
            +[](uint8_t *payload, const size_t size)-> Variant {
                using T = std::variant_alternative_t<I, Variant>;
                return Mc::Network::Serialize::Deserialize<T>(payload, size);
            }...
        };
    }

    constexpr auto deserializableTable = MakeDeserializableTable<Mc::Network::Packet>(
        std::make_index_sequence<std::variant_size_v<Mc::Network::Packet> >{});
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

    RemoteClientNetworkChannel::~RemoteClientNetworkChannel() {
        if (m_peer) {
            enet_peer_disconnect_now(m_peer, 0);
        }
        if (m_host) {
            enet_host_destroy(m_host);
        }
    }

    void RemoteClientNetworkChannel::SendPacket(const Packet &packet) {
        m_buffer.clear();
        uint8_t packetId = static_cast<uint8_t>(packet.index());
        m_buffer.push_back(packetId);
        std::visit([&](auto &&arg) {
            auto serialized = Serialize::Serialize(arg);
            m_buffer.insert(m_buffer.end(), serialized.begin(), serialized.end());
        }, packet);

        const ChannelType channel = ChannelLookup[packet.index()];
        ENetPacket *p = enet_packet_create(m_buffer.data(), m_buffer.size(),
                                           channel == ChannelType::LIGHT_NON_RELIABLE ? 0 : ENET_PACKET_FLAG_RELIABLE);
        enet_peer_send(m_peer, std::to_underlying(channel), p);
    }

    void RemoteClientNetworkChannel::ReceivePackets(std::vector<Packet> &outPackets) {
        outPackets.clear();
        ENetEvent event;
        while (enet_host_service(m_host, &event, 0) > 0) {
            switch (event.type) {
                case ENET_EVENT_TYPE_RECEIVE: {
                    if (event.packet->dataLength < 1) {
                        LOG_ERROR("Packet size is less than 1");
                        enet_packet_destroy(event.packet);
                        continue;
                    }
                    uint8_t packetId = event.packet->data[0];
                    if (packetId >= deserializableTable.size()) {
                        LOG_ERROR("PacketIt is not register");
                        enet_packet_destroy(event.packet);
                        continue;
                    }

                    uint8_t *payload = event.packet->data + 1;
                    const size_t payloadSize = event.packet->dataLength - 1;
                    outPackets.emplace_back(deserializableTable[packetId](payload, payloadSize));

                    enet_packet_destroy(event.packet);
                    break;
                }
                case ENET_EVENT_TYPE_DISCONNECT:
                    LOG_ERROR("Disconnected from server");
                    break;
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

    RemoteServerNetworkChannel::~RemoteServerNetworkChannel() {
        if (m_host) {
            enet_host_destroy(m_host);
        }
    }

    void RemoteServerNetworkChannel::SendPacket(const Packet &packet,const std::vector<uint8_t>& targetsID) {
        if (targetsID.empty()) return;
        m_buffer.clear();
        uint8_t packetId = static_cast<uint8_t>(packet.index());
        m_buffer.push_back(packetId);
        std::visit([&](auto &&arg) {
            auto serialized = Serialize::Serialize(arg);
            m_buffer.insert(m_buffer.end(), serialized.begin(), serialized.end());
        }, packet);

        const ChannelType channel = ChannelLookup[packet.index()];
        ENetPacket *p = enet_packet_create(m_buffer.data(), m_buffer.size(),
                                           channel == ChannelType::LIGHT_NON_RELIABLE ? 0 : ENET_PACKET_FLAG_RELIABLE);
            for (uint8_t targetID: targetsID) {
                enet_peer_send(&m_host->peers[targetID], std::to_underlying(channel), p);
            }
    }

    void RemoteServerNetworkChannel::SendPacket(const Packet &packet) {
        m_buffer.clear();
        uint8_t packetId = static_cast<uint8_t>(packet.index());
        m_buffer.push_back(packetId);
        std::visit([&](auto &&arg) {
            auto serialized = Serialize::Serialize(arg);
            m_buffer.insert(m_buffer.end(), serialized.begin(), serialized.end());
        }, packet);

        const ChannelType channel = ChannelLookup[packet.index()];
        ENetPacket *p = enet_packet_create(m_buffer.data(), m_buffer.size(),
                                           channel == ChannelType::LIGHT_NON_RELIABLE ? 0 : ENET_PACKET_FLAG_RELIABLE);
        enet_host_broadcast(m_host, std::to_underlying(channel), p);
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
                    if (event.packet->dataLength < 1) {
                        LOG_ERROR("Packet size is less than 1");
                        enet_packet_destroy(event.packet);
                        continue;
                    }
                    uint8_t packetId = event.packet->data[0];
                    if (packetId >= deserializableTable.size()) {
                        LOG_ERROR("PacketIt is not register");
                        enet_packet_destroy(event.packet);
                        continue;
                    }

                    uint8_t *payload = event.packet->data + 1;
                    const size_t payloadSize = event.packet->dataLength - 1;
                    outPackets.emplace_back(deserializableTable[packetId](payload, payloadSize),
                                            event.peer->incomingPeerID);

                    enet_packet_destroy(event.packet);
                    break;
                }
                case ENET_EVENT_TYPE_DISCONNECT:
                    outPackets.emplace_back(IncomingPacket{
                        Packet{NetworkEvents::PlayerDisconnected}, static_cast<uint8_t>(event.peer->incomingPeerID)
                    });
                    LOG_INFO("Player Disconnected from server");
                    break;
            }
        }
    }
}
