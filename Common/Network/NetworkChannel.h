#pragma once

#include "NetworkTypes.h"
#include "Common/Log/Log.h"
#include "Common/Utils/AsyncQueue.h"

namespace Mc::Network {
    class NetworkChannel {
    public:
        virtual ~NetworkChannel() = default;

        virtual void SendPacket(const Packet &packet) =0;

        virtual void ReceivePackets(std::vector<Packet> &outPackets) = 0;
    };


    class ServerNetworkChannel {
    public:
        virtual ~ServerNetworkChannel() = default;

        virtual void SendPacket(const Packet &packet,const std::vector<uint8_t>& targetsID ) =0;
        virtual void SendPacket(const Packet &packet) =0;

        virtual void ReceivePackets(std::vector<IncomingPacket> &outPackets) = 0;
    };
};
