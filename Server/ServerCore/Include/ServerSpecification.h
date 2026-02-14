#pragma once
#include <memory>
#include "Common/Utils/AsyncQueue.h"
#include "Common/Network/RemoteNetworkChannel.h"
#include "Common/Network/LocalNetworkChannel.h"

namespace Mc::Server {
    struct ServerSpecification {
        virtual ~ServerSpecification()=default;

        virtual std::unique_ptr<Network::ServerNetworkChannel> CreateServerChannel()=0;

        int seed{};
    };

    struct LocalServerSpecification : ServerSpecification {

        std::unique_ptr<Network::ServerNetworkChannel> CreateServerChannel() override {
            return std::make_unique<Network::LocalServerNetworkChannel>(qToClient, qToServer);
        };

        std::unique_ptr<Network::NetworkChannel> CreateClientChannel() {
            return std::make_unique<Network::LocalNetworkChannel>(qToServer, qToClient);
        };

    private:
        std::shared_ptr<AsyncQueue<Network::Packet> > qToServer=std::make_shared<AsyncQueue<Network::Packet>>();
        std::shared_ptr<AsyncQueue<Network::Packet> > qToClient=std::make_shared<AsyncQueue<Network::Packet>>();
    };


    struct RemoteSpecification : ServerSpecification {
        std::unique_ptr<Network::ServerNetworkChannel> CreateServerChannel() override {
            LOG_ERROR("remote not implemented yet");
            return std::make_unique<Network::RemoteServerNetworkChannel>();
        };
    };
}
