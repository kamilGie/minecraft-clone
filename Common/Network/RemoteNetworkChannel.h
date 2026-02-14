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

        void SendPacket(const Packet &packet ) override;

        void ReceivePackets(std::vector<Packet> &outPackets) override;
    };

    class RemoteServerNetworkChannel : public ServerNetworkChannel {
        ENetHost *m_host;
        ENetAddress m_address{};
        std::vector<uint8_t> m_buffer;

    public:
        RemoteServerNetworkChannel();
        ~RemoteServerNetworkChannel() override;

        void SendPacket(const Packet &packet,const std::vector<uint8_t>& targetsID) override;
        void SendPacket(const Packet &packet ) override;

        void ReceivePackets(std::vector<IncomingPacket> &outPackets) override;
    };
}
