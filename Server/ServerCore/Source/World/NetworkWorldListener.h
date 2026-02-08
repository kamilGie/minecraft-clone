#pragma once

#include "Common/Network/NetworkChannel.h"
#include "Common/World/WorldListener.h"
#include "Common/World/World.h"

namespace Mc::Server {
    class NetworkWorldListener : public WorldListener {
        Network::NetworkChannel *m_networkChannel;
        RemotePlayer* m_remotePlayers;
    public:
        NetworkWorldListener( Network::NetworkChannel *networkChannel, RemotePlayer* remotePlayer ) : m_networkChannel(networkChannel), m_remotePlayers(remotePlayer) {};

        void OnChunkLoaded(const ChunkPos &chunkPos) override;
        void OnBlockChanged(int x, int y, int z, Mc::Block::Type) override;
    };

    inline void NetworkWorldListener::OnChunkLoaded(const ChunkPos &chunkPos) {
        m_remotePlayers->m_chunkGenerated.insert(chunkPos);
        m_networkChannel->SendPacket(*m_world->GetChunkData(chunkPos));
    }

    inline void NetworkWorldListener::OnBlockChanged(int x, int y, int z, Block::Type newType) {
        m_networkChannel->SendPacket(BlockChange({x, y, z}, newType));
    }
}
