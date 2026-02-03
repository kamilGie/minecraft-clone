#include "GameServer.h"
#include "Common/Log/Log.h"

int main() {
    Log::Init();
    Mc::Server::GameServer gameServer;
    gameServer.start();
}
