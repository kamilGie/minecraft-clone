#pragma once

#include "Common/Network/NetworkChannel.h"
#include "Common/World/WorldListener.h"
#include "Common/World/World.h"

namespace Mc{
    class NetworkClientWorldListener : public WorldListener {
        Network::NetworkChannel *m_networkChannel;

    public:
        explicit NetworkClientWorldListener( Network::NetworkChannel *networkChannel) : m_networkChannel(networkChannel) {};

        void OnBlockChanged(int x, int y, int z, Mc::Block::Type, bool localPlayerChange = true) override;
    };

    inline void NetworkClientWorldListener::OnBlockChanged(int x, int y, int z, Mc::Block::Type newType, const bool localPlayerChange) {
        if (localPlayerChange) {
            m_networkChannel->SendPacket(BlockChange({x, y, z}, newType));
        }
    }
}
