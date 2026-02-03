#include "ImguiLayer.h"
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>

#include "../Application.h"
#include "../InputEvents.h"
#include "Common/Log/Log.h"

Core::ImGuiLayer::ImGuiLayer() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    (void) io;

    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    ImGui::StyleColorsDark();

    GLFWwindow *window = Application::Get().GetWindow()->GetHandle();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 410");
}

Core::ImGuiLayer::~ImGuiLayer() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void Core::ImGuiLayer::OnUpdate(float ts) {
}

void Core::ImGuiLayer::OnRender() {
}

void Core::ImGuiLayer::OnImGuiRender() {
# ifdef ENABLE_LOGGING
    // Log::GetImGuiSink()->OnImGuiRender();
# endif
}

void Core::ImGuiLayer::OnEvent(Event &event) {
    const ImGuiIO &io = ImGui::GetIO();
    EventDispatcher dispatcher(event);

    dispatcher.Dispatch<MouseButtonPressedEvent>([&io](auto &) { return io.WantCaptureMouse; });
    dispatcher.Dispatch<MouseButtonReleasedEvent>([&io](auto &) { return io.WantCaptureMouse; });
    dispatcher.Dispatch<MouseScrolledEvent>([&io](auto &) { return io.WantCaptureMouse; });

    dispatcher.Dispatch<KeyPressedEvent>([&io](auto &) { return io.WantCaptureKeyboard; });
    dispatcher.Dispatch<KeyReleasedEvent>([&io](auto &) { return io.WantCaptureKeyboard; });
}

void Core::ImGuiLayer::Begin() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    ImGui::Begin("Panel Gracza");
}

void Core::ImGuiLayer::End() {
    ImGui::End();
    ImGuiIO &io = ImGui::GetIO();
    Application &app = Application::Get();
    io.DisplaySize = ImVec2(app.GetWindow()->GetFramebufferSize().x, app.GetWindow()->GetFramebufferSize().y);

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
        GLFWwindow *backup_current_context = glfwGetCurrentContext();
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();
        glfwMakeContextCurrent(backup_current_context);
    }
}
