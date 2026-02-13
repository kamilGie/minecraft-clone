#pragma once

#include "NetworkTypes.h"
#include "Common/Log/Log.h"
#include "Common/Utils/AsyncQueue.h"

namespace Mc::Network {
    class NetworkChannel {
    public:
        virtual ~NetworkChannel() = default;

        virtual void SendPacket(const Packet &packet, uint8_t targetId = TARGET_DEFAULT) =0;

        virtual void ReceivePackets(std::vector<IncomingPacket> &outPackets) = 0;
    };
};
