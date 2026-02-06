#pragma once
#include <memory>
#include <stop_token>

namespace Mc::Server {
    struct ServerSpecification;

    void StartServer(std::unique_ptr<ServerSpecification> spec,std::stop_token st);

}
