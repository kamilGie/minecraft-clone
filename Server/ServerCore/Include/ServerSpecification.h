#pragma once
#include <memory>
#include "Common/Utils/AsyncQueue.h"
#include "Common/Network/NetworkChannel.h"

namespace Mc::Server {
    struct GameServerSpecification {
        virtual ~GameServerSpecification()=default;

        virtual std::unique_ptr<Network::NetworkChannel> CreateServerChannel()=0;

        int seed{};
    };

    struct GameServerSpecificationLocal : GameServerSpecification {

        std::unique_ptr<Network::NetworkChannel> CreateServerChannel() override {
            return std::make_unique<Network::LocalNetworkChannel>(qToClient, qToServer);
        };

        std::unique_ptr<Network::NetworkChannel> CreateClientChannel() {
            return std::make_unique<Network::LocalNetworkChannel>(qToServer, qToClient);
        };

    private:
        std::shared_ptr<AsyncQueue<Network::Packet> > qToServer=std::make_shared<AsyncQueue<Network::Packet>>();
        std::shared_ptr<AsyncQueue<Network::Packet> > qToClient=std::make_shared<AsyncQueue<Network::Packet>>();
    };


    struct GameServerSpecificationRemote : GameServerSpecification {
        std::unique_ptr<Network::NetworkChannel> CreateServerChannel() override {
            LOG_ERROR("remote not implemented yet");
            return std::make_unique<Network::RemoteNetworkChannel>();
        };
    };
}
