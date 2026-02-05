#pragma once
#include "Common/Network/NetworkChannel.h"
#include "Common/Utils/AsyncQueue.h"
#include "Common/Network/NetworkTypes.h"


namespace Mc::Server {
    class GameServer {
    public:
        explicit GameServer(std::unique_ptr<NetworkChannel> networkChannel);

        std::unique_ptr<NetworkChannel> m_networkChannel;
        void Start();
    };
}
