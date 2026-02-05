#pragma once
#include "Common/Network/NetworkChannel.h"
#include "Common/Utils/AsyncQueue.h"

namespace Mc::Server {
    struct GameServerSpecification {
        virtual ~GameServerSpecification()=default;

        virtual std::unique_ptr<NetworkChannel> CreateServerChannel()=0;

        int seed{};
    };

    struct GameServerSpecificationLocal : GameServerSpecification {

        std::unique_ptr<NetworkChannel> CreateServerChannel() override {
            return std::make_unique<LocalNetworkChannel>(qToClient.get(), qToServer.get());
        };

        std::unique_ptr<NetworkChannel> CreateClientChannel() {
            return std::make_unique<LocalNetworkChannel>(qToServer.get(), qToClient.get());
        };

    private:
        std::shared_ptr<AsyncQueue<Packet> > qToServer=std::make_shared<AsyncQueue<Packet>>();
        std::shared_ptr<AsyncQueue<Packet> > qToClient=std::make_shared<AsyncQueue<Packet>>();
    };

    class GameServer {
    public:
        explicit GameServer(std::unique_ptr<GameServerSpecification> spec);

        std::unique_ptr<NetworkChannel> m_networkChannel;
        std::unique_ptr<GameServerSpecification> m_spec;

        void Start();
    };
}
