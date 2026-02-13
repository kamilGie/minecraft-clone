#pragma once

#include <enet.h>
#include "NetworkChannel.h"

namespace Mc::Network {
    class RemoteClientNetworkChannel : public NetworkChannel {
        ENetHost *m_host;
        ENetAddress m_address{};
        ENetPeer *m_peer{};
        std::vector<uint8_t> m_buffer;

    public:
        RemoteClientNetworkChannel();
        ~RemoteClientNetworkChannel() override;

        void SendPacket(const Packet &packet, uint8_t targetId = TARGET_DEFAULT) override;

        void ReceivePackets(std::vector<IncomingPacket> &outPackets) override;
    };

    class RemoteServerNetworkChannel : public NetworkChannel {
        ENetHost *m_host;
        ENetAddress m_address{};
        std::vector<uint8_t> m_buffer;

    public:
        RemoteServerNetworkChannel();
        ~RemoteServerNetworkChannel() override;

        void SendPacket(const Packet &packet, uint8_t targetId = TARGET_DEFAULT) override;

        void ReceivePackets(std::vector<IncomingPacket> &outPackets) override;
    };
}
