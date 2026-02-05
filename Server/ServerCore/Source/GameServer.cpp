#include "GameServer.h"
#include "Common/Log/Log.h"

namespace {
    constexpr int TPS = 20;
    constexpr std::chrono::duration<double> TimePerTick = std::chrono::duration<double>(1.0/TPS);
}

namespace Mc::Server {

    GameServer::GameServer(std::unique_ptr<GameServerSpecification> spec):m_spec(std::move(spec)) {
        LOG_INFO("Server Init");
        m_networkChannel = m_spec->CreateServerChannel();
    }

    void GameServer::Start() {
        LOG_INFO("Server started");
        auto lastTime = std::chrono::steady_clock::now();

        std::vector<Packet> packets;
        bool running = true;
        while (running) {
            auto now = std::chrono::steady_clock::now();
            std::chrono::duration<double> frameTime = now - lastTime;
            lastTime = now;

            m_networkChannel->ReceivePackets(packets);
            for (auto & packet : packets) {
                LOG_INFO("server: recived packet {}");
            }

            double timeLeft = TimePerTick.count() - frameTime.count();
            if (timeLeft > 0.001) {
                std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(timeLeft)));
            }
        }
    }
}
