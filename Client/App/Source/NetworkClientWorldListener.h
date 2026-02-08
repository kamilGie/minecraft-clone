#pragma once

#include "Common/Network/NetworkChannel.h"
#include "Common/World/WorldListener.h"
#include "Common/World/World.h"

namespace Mc{
    class NetworkClientWorldListener : public WorldListener {
        Network::NetworkChannel *m_networkChannel;

    public:
        explicit NetworkClientWorldListener( Network::NetworkChannel *networkChannel) : m_networkChannel(networkChannel) {};

        void OnBlockChanged(int x, int y, int z, Block::Type) override;
    };

    inline void NetworkClientWorldListener::OnBlockChanged(int x, int y, int z, Block::Type newType) {
        m_networkChannel->SendPacket(BlockChange({x, y, z}, newType));
    }
}
