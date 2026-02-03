#include "Application.h"

#include "Renderer/GLUtils.h"

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>

#include <assert.h>
#include <ranges>

#ifdef ENABLE_IMGUI
#include "ImGui/ImguiLayer.h"
#endif

#include "Common/Log/Log.h"
#include "Renderer/Renderer.h"

namespace Core {
    class ImGuiLayer;
    static Application *s_Application = nullptr;

    static void GLFWErrorCallback(int error, const char *description) {
        CORE_FATAL("[GLFW Error]: {0}", description);
    }

    Application::Application(const ApplicationSpecification &specification)
        : m_Specification(specification) {
        s_Application = this;
        Log::Init();

        glfwSetErrorCallback(GLFWErrorCallback);
        glfwInit();

        // Set window title to app name if empty
        if (m_Specification.WindowSpec.Title.empty())
            m_Specification.WindowSpec.Title = m_Specification.Name;

        m_Specification.WindowSpec.EventCallback = [this](Event &event) { RaiseEvent(event); };

        m_Window = std::make_shared<Window>(m_Specification.WindowSpec);
        m_Window->Create();
        Renderer::Init();

# ifdef ENABLE_IMGUI
        m_LayerStack.PushOverlay<ImGuiLayer>();
#endif

        CORE_INFO("Application started");

        Renderer::Utils::InitOpenGLDebugMessageCallback();
    }

    Application::~Application() {
        m_Window->Destroy();
        m_LayerStack.clear();
        glfwTerminate();

        s_Application = nullptr;
    }

    void Application::Run() {
        m_Running = true;

        float lastTime = GetTime();

        // Main Application loop
        while (m_Running) {
            glfwPollEvents();

            if (m_Window->ShouldClose()) {
                Stop();
                break;
            }

            float currentTime = GetTime();
            float timestep = glm::clamp(currentTime - lastTime, 0.001f, 0.1f);
            lastTime = currentTime;

            // Main layer update here
            for (const std::unique_ptr<Layer> &layer: m_LayerStack)
                layer->OnUpdate(timestep);

            // NOTE: rendering can be done elsewhere (eg. render thread)
            for (const std::unique_ptr<Layer> &layer: m_LayerStack)
                layer->OnRender();

# ifdef ENABLE_IMGUI
            ImGuiLayer::Begin();
            for (const std::unique_ptr<Layer> &layer: m_LayerStack)
                layer->OnImGuiRender();
            ImGuiLayer::End();
# endif

            m_Window->Update();
        }
    }

    void Application::Stop() {
        m_Running = false;
    }

    void Application::RaiseEvent(Event &event) {
        for (auto &layer: std::views::reverse(m_LayerStack)) {
            layer->OnEvent(event);
            if (event.Handled)
                break;
        }
    }

    glm::vec2 Application::GetFramebufferSize() const {
        return m_Window->GetFramebufferSize();
    }

    Application &Application::Get() {
        assert(s_Application);
        return *s_Application;
    }

    float Application::GetTime() {
        return (float) glfwGetTime();
    }
}
