#pragma once

#include "NetworkTypes.h"
#include "Common/Utils/AsyncQueue.h"

namespace Mc {
    class NetworkChannel {
    public:
        virtual ~NetworkChannel() = default;

        virtual void SendPacket(const Packet &packet) =0;

        virtual void ReceivePackets(std::vector<Packet>& outPackets) = 0;
    };

    class LocalNetworkChannel : public NetworkChannel {
        AsyncQueue<Packet> *m_sendQueue;
        AsyncQueue<Packet> *m_receiveQueue;

    public:
        LocalNetworkChannel(AsyncQueue<Packet> *sendQueue, AsyncQueue<Packet> *receiveQueue) : m_sendQueue(sendQueue),
            m_receiveQueue(receiveQueue) {
        };

        void SendPacket(const Packet &packet) override {
            m_sendQueue->Push(packet);
        }

        void ReceivePackets(std::vector<Packet>& outPackets) override {
            outPackets = m_receiveQueue->PopAll();
        }
    };
}
