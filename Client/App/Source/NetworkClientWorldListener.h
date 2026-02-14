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

        void OnBlockChanged(BlockChange blockChange, uint8_t playerId = LOCAL_PLAYER_ID) override;
    };

    inline void NetworkClientWorldListener::OnBlockChanged(BlockChange blockChange, const uint8_t playerId) {
        if (playerId == LOCAL_PLAYER_ID) {
            m_networkChannel->SendPacket(blockChange);
        }
    }
}
