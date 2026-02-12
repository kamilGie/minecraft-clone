#include "GameLayer.h"
#include "Core/Application.h"
#include "GameDefines.h"

#include "HudLayer.h"

int main() {
    Core::ApplicationSpecification appSpec;
    appSpec.Name = "Architecture";
    appSpec.WindowSpec.Width = Mc::WINDOW_WIDTH;
    appSpec.WindowSpec.Height = Mc::WINDOW_HEIGHT;

    Mc::GameSpecification gameSpec;
    gameSpec.sessionType=Mc::SessionType::Singleplayer;

    Core::Application application(appSpec);
    application.PushLayer<Mc::GameLayer>(gameSpec);
    application.PushLayer<Mc::HudLayer>();
    application.Run();
}
