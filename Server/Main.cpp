#include <iostream>

#include "ServerSpecification.h"
#include "StartServer.h"
#include "Common/Log/Log.h"
#include <thread>

int main() {
    Log::Init();
    std::stop_source stopSource;
    auto spec = std::make_unique<Mc::Server::RemoteSpecification>();

    std::jthread serverThread([&spec](std::stop_token st) { Mc::Server::StartServer(std::move(spec), st); });

    std::string command;
    while (true) {
        std::cin >> command;

        if (command == "stop") {
            LOG_INFO("server stop");
            stopSource.request_stop();
            break;
        }
    }
}
