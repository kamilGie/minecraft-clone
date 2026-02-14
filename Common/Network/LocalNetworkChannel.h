#pragma once
#include "NetworkChannel.h"

namespace Mc::Network {
    class LocalNetworkChannel : public NetworkChannel {
        std::shared_ptr<AsyncQueue<Packet> > m_sendQueue;
        std::shared_ptr<AsyncQueue<Packet> > m_receiveQueue;

    public:
        LocalNetworkChannel(std::shared_ptr<AsyncQueue<Packet> > sendQueue,
                            std::shared_ptr<AsyncQueue<Packet> > receiveQueue);

        void SendPacket(const Packet &packet ) override;

        void ReceivePackets(std::vector<Packet> &outPackets) override;
    };


    class LocalServerNetworkChannel : public ServerNetworkChannel {
        std::shared_ptr<AsyncQueue<Packet> > m_sendQueue;
        std::shared_ptr<AsyncQueue<Packet> > m_receiveQueue;

    public:
        LocalServerNetworkChannel(std::shared_ptr<AsyncQueue<Packet> > sendQueue,
                                  std::shared_ptr<AsyncQueue<Packet> > receiveQueue);

        void SendPacket(const Packet &packet,const std::vector<uint8_t>& targets) override;

        void SendPacket(const Packet &packet) override;

        void ReceivePackets(std::vector<IncomingPacket> &outPackets) override;
    };
}
