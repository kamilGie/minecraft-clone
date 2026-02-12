#pragma once
#include "NetworkChannel.h"
namespace Mc::Network{
    class LocalNetworkChannel : public NetworkChannel {
        std::shared_ptr<AsyncQueue<Packet> > m_sendQueue;
        std::shared_ptr<AsyncQueue<Packet> > m_receiveQueue;

    public:
        LocalNetworkChannel(std::shared_ptr<AsyncQueue<Packet> > sendQueue,
                            std::shared_ptr<AsyncQueue<Packet> > receiveQueue);

        void SendPacket(const Packet &packet,uint8_t senderToId=TARGET_DEFAULT) override;

        void ReceivePackets(std::vector<IncomingPacket> &outPackets) override;
    };
}
