#pragma once

#include "Common/Network/NetworkChannel.h"
#include "Common/World/WorldListener.h"
#include "Common/World/World.h"

namespace Mc {
    class NetworkClientWorldListener : public WorldListener {
        Network::NetworkChannel *m_networkChannel;

    public:
        explicit
        NetworkClientWorldListener(Network::NetworkChannel *networkChannel) : m_networkChannel(networkChannel) {
        };

        void OnBlockChanged(BlockChange blockChange, std::optional<uint8_t> playerId ) override;
    };

    inline void NetworkClientWorldListener::OnBlockChanged(BlockChange blockChange, std::optional<uint8_t> playerId ) {
        if (playerId != SERVER_ID) {
            m_networkChannel->SendPacket(blockChange);
        }
    }
}
