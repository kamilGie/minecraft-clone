#include "GameServer.h"
#include "Common/Log/Log.h"

namespace {
    constexpr int TPS = 20;
    constexpr std::chrono::duration<double> TimePerTick = std::chrono::duration<double>(1.0/TPS);
}

namespace Mc::Server {

    GameServer::GameServer(std::unique_ptr<ServerSpecification> spec,std::stop_token st):m_spec(std::move(spec)),m_st(std::move(st)) {
        LOG_INFO("Server Init");
        m_networkChannel = m_spec->CreateServerChannel();
    }

    void GameServer::Start() {
        LOG_INFO("Server started");
        auto nextTickTime = std::chrono::steady_clock::now();
        std::vector<Network::Packet> packets;
        while (!m_st.stop_requested()) {
            m_networkChannel->ReceivePackets(packets);
            for (const auto& packet : packets) {
                LOG_INFO("server: recived packet {}",std::get<Network::Player>(packet).position);
            }

            nextTickTime += std::chrono::duration_cast<std::chrono::steady_clock::duration>(TimePerTick);
            std::this_thread::sleep_until(nextTickTime);
        }
    }
}
