#include "GameLayer.h"
#include "Core/Application.h"

#include "HudLayer.h"

int main() {
    Core::ApplicationSpecification appSpec;
    appSpec.Name = "Architecture";
    appSpec.WindowSpec.Width = 1920;
    appSpec.WindowSpec.Height = 1080;

    Core::Application application(appSpec);
    application.PushLayer<Mc::GameLayer>();
    application.PushLayer<Mc::HudLayer>();
    application.Run();
}
