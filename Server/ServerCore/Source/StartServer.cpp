#include "StartServer.h"

#include "GameServer.h"
#include "ServerSpecification.h"

namespace Mc::Server {
    void StartServer(std::unique_ptr<GameServerSpecification> spec, std::stop_token st) {
        GameServer server{std::move(spec), std::move(st)};
        server.Start();
    }
}
