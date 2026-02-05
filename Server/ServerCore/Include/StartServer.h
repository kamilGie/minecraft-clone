#pragma once
#include <memory>
#include <stop_token>

namespace Mc::Server {
    struct GameServerSpecification;

    void StartServer(std::unique_ptr<GameServerSpecification> spec,std::stop_token st);

}
