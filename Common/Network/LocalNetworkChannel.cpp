//
// Created by Kamil Gieras on 12/02/2026.
//

#include "LocalNetworkChannel.h"

Mc::Network::LocalNetworkChannel::LocalNetworkChannel(std::shared_ptr<AsyncQueue<Packet>> sendQueue,
    std::shared_ptr<AsyncQueue<Packet>> receiveQueue): m_sendQueue(sendQueue),
                                                       m_receiveQueue(receiveQueue) {
}

void Mc::Network::LocalNetworkChannel::SendPacket(const Packet &packet, uint8_t senderToId) {
    m_sendQueue->Push(packet);
}

void Mc::Network::LocalNetworkChannel::ReceivePackets(std::vector<IncomingPacket> &outPackets) {
    auto rawPackets = m_receiveQueue->PopAll();

    outPackets.clear();
    outPackets.reserve(rawPackets.size());

    for (auto &rawPacket: rawPackets) {
        IncomingPacket envelope;
        envelope.packet = std::move(rawPacket);

        outPackets.push_back(std::move(envelope));
    }
}
