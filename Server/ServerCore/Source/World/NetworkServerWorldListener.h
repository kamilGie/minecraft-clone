#pragma once


#include "Common/Network/NetworkChannel.h"
#include "Common/World/WorldListener.h"
#include "Common/World/World.h"

namespace Mc::Server {
    class NetworkServerWorldListener : public WorldListener {
        Network::ServerNetworkChannel *m_networkChannel;
        std::array<std::shared_ptr<RemotePlayer>, 32> *m_remotePlayers;

    public:
        NetworkServerWorldListener(Network::ServerNetworkChannel *networkChannel,
                                   std::array<std::shared_ptr<RemotePlayer>, 32> *remotePlayer) : m_networkChannel(
            networkChannel), m_remotePlayers(remotePlayer) {
        }

        void OnChunkLoaded(const ChunkPos &chunkPos, std::optional<uint8_t> playerId) override;

        void OnBlockChanged(BlockChange blockChange, std::optional<uint8_t> playerId) override {
            std::vector<uint8_t> playersIDtoSend{};
            auto chunkPos = PositionToChunkPos(blockChange.pos);
            for (const auto &remotePlayer: *m_remotePlayers) {
                if (remotePlayer && remotePlayer->chunksLoaded.contains(chunkPos) && remotePlayer->playerId != playerId) {
                    playersIDtoSend.push_back(remotePlayer->playerId);
                }
            }
            m_networkChannel->SendPacket(blockChange, playersIDtoSend);
        }
    };

    inline void NetworkServerWorldListener::OnChunkLoaded(const ChunkPos &chunkPos, std::optional<uint8_t> playerId) {
        assert(playerId.has_value());
        m_remotePlayers->at(playerId.value()).get()->chunksLoaded.insert(chunkPos);
        m_networkChannel->SendPacket(*m_world->GetChunkData(chunkPos), {playerId.value()});
    }
}
