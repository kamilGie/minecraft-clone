#pragma once


#include "Common/Network/NetworkChannel.h"
#include "Common/World/WorldListener.h"
#include "Common/World/World.h"

namespace Mc::Server {
    class NetworkServerWorldListener : public WorldListener {
        Network::NetworkChannel *m_networkChannel;
        std::array<std::shared_ptr<RemotePlayer>,32>* m_remotePlayers;
    public:
        NetworkServerWorldListener( Network::NetworkChannel *networkChannel, std::array<std::shared_ptr<RemotePlayer>,32>* remotePlayer ) : m_networkChannel(networkChannel), m_remotePlayers(remotePlayer) {
        }

        void OnChunkLoaded(const ChunkPos &chunkPos) override;
        void OnBlockChanged(int x, int y, int z, Mc::Block::Type newType, bool localPlayerChange = true) override {
            m_networkChannel->SendPacket(BlockChange{{x,y,z},newType});
        };
    };

    inline void NetworkServerWorldListener::OnChunkLoaded(const ChunkPos &chunkPos) {
        for (auto rp : *m_remotePlayers) {
            if (rp  && !rp->m_chunkGenerated.contains(chunkPos)) {
                rp->m_chunkGenerated.insert(chunkPos);
                m_networkChannel->SendPacket(*m_world->GetChunkData(chunkPos),rp->playerId);
            }
        }
    }
}
