#pragma once

#include "NetworkTypes.h"
#include "Common/Log/Log.h"
#include "Common/Utils/AsyncQueue.h"

namespace Mc::Network {
    class NetworkChannel {
    public:
        virtual ~NetworkChannel() = default;

        virtual void SendPacket(const Packet &packet) =0;

        virtual void ReceivePackets(std::vector<Packet>& outPackets) = 0;
    };

    class LocalNetworkChannel : public NetworkChannel {
        std::shared_ptr<AsyncQueue<Packet>> m_sendQueue;
        std::shared_ptr<AsyncQueue<Packet>> m_receiveQueue;

    public:
        LocalNetworkChannel(std::shared_ptr<AsyncQueue<Packet>> sendQueue, std::shared_ptr<AsyncQueue<Packet>> receiveQueue) : m_sendQueue(sendQueue),
            m_receiveQueue(receiveQueue) {
        };

        void SendPacket(const Packet &packet) override {
            m_sendQueue->Push(packet);
        }

        void ReceivePackets(std::vector<Packet>& outPackets) override {
            outPackets = m_receiveQueue->PopAll();
        }
    };


    class RemoteNetworkChannel : public NetworkChannel {
    public:
        void SendPacket(const Packet &packet) override {
            LOG_ERROR("remote not implemented yet");
            assert(false);
        }

        void ReceivePackets(std::vector<Packet>& outPackets) override {
            LOG_ERROR("remote not implemented yet");
            assert(false);
        }
    };
}
