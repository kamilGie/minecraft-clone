#pragma once
#include "Common/Network/NetworkChannel.h"
#include "Common/Utils/AsyncQueue.h"
#include "../Include/ServerSpecification.h"

namespace Mc::Server {
    class GameServer {
    public:
        explicit GameServer(std::unique_ptr<ServerSpecification> spec,std::stop_token st);
        void Start();

    private:
        std::unique_ptr<Network::NetworkChannel> m_networkChannel;
        std::unique_ptr<ServerSpecification> m_spec;
        std::stop_token m_st;
    };
}
