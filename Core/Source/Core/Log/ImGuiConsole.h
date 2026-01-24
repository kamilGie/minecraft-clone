#pragma once

#include "spdlog/sinks/base_sink.h"
#include <vector>
#include <string>
#include <imgui.h>

struct ConsoleMessage {
    std::string Message;
    spdlog::level::level_enum Level;
};

template<typename Mutex>
class ImGuiConsoleSink : public spdlog::sinks::base_sink<Mutex> {
public:
    std::vector<ConsoleMessage> Buffer;
    bool AutoScroll = true;
    bool ScrollToBottom = false;

    // To woła spdlog, gdy przychodzi nowa wiadomość
    void sink_it_(const spdlog::details::log_msg &msg) override {
        spdlog::memory_buf_t formatted;
        spdlog::sinks::base_sink<Mutex>::formatter_->format(msg, formatted);

        // Zamiana na string i dodanie do bufora
        Buffer.push_back({fmt::to_string(formatted), msg.level});

        if (AutoScroll)
            ScrollToBottom = true;
    }

    void flush_() override {
    }

    void OnImGuiRender() {
        ImGui::Begin("Console");

        if (ImGui::Button("Clear"))
            Buffer.clear();

        ImGui::SameLine();
        ImGui::Checkbox("Auto-scroll", &AutoScroll);

        ImGui::Separator();

        ImGui::BeginChild("ScrollingRegion", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);

        for (const auto &msg: Buffer) {
            ImVec4 color;
            bool hasColor = true;

            switch (msg.Level) {
                case spdlog::level::trace: color = ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
                    break; // Szary
                case spdlog::level::debug: color = ImVec4(0.0f, 0.5f, 1.0f, 1.0f);
                    break; // Niebieski
                case spdlog::level::info: color = ImVec4(0.0f, 1.0f, 0.0f, 1.0f);
                    break; // Zielony
                case spdlog::level::warn: color = ImVec4(1.0f, 1.0f, 0.0f, 1.0f);
                    break; // Żółty
                case spdlog::level::err: color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                    break; // Czerwony
                case spdlog::level::critical: color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                    break; // Czerwony
                default: hasColor = false;
            }

            if (hasColor) ImGui::PushStyleColor(ImGuiCol_Text, color);
            ImGui::TextUnformatted(msg.Message.c_str());
            if (hasColor) ImGui::PopStyleColor();
        }

        if (ScrollToBottom && AutoScroll) {
            ImGui::SetScrollHereY(1.0f);
            ScrollToBottom = false;
        }

        ImGui::EndChild();
        ImGui::End();
    }
};
