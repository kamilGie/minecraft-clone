#pragma once

#include <enet.h>
#include "NetworkChannel.h"

namespace Mc::Network {
    class RemoteClientNetworkChannel : public NetworkChannel {
        ENetHost *m_host;
        ENetAddress m_address{};
        ENetPeer *m_peer{};

    public:
        RemoteClientNetworkChannel();

        void SendPacket(const Packet &packet, uint8_t targetId = TARGET_DEFAULT) override;

        void ReceivePackets(std::vector<IncomingPacket> &outPackets) override;
    };

    class RemoteServerNetworkChannel : public NetworkChannel {
        ENetHost *m_host;
        ENetAddress m_address{};

    public:
        RemoteServerNetworkChannel();

    private:
        void BrodcastToAll(ENetPacket *packet) const;

    public:

        void SendPacket(const Packet &packet, uint8_t targetId = TARGET_DEFAULT) override;

        void ReceivePackets(std::vector<IncomingPacket> &outPackets) override;
    };
}
