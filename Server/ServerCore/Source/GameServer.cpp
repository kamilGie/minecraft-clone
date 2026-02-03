//
// Created by kgieras on 3.02.2026.
//

#include "GameServer.h"

#include "Common/Log/Log.h"

namespace Mc::Server {
    GameServer::GameServer() {
        LOG_INFO("Server Init");
    }

    void GameServer::start() {
        LOG_INFO("Server started");
        while (true) {
        }
    }
}
