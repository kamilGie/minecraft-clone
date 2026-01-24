#pragma once

#include <algorithm>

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
    bool m_autoScroll = true;
    bool m_scrollToBottom = false;
    uint32_t m_logLevelFilter = (1 << spdlog::level::info) |
                              (1 << spdlog::level::warn) |
                              (1 << spdlog::level::err) |
                              (1 << spdlog::level::critical);
    ImGuiTextFilter m_filter;

    void sink_it_(const spdlog::details::log_msg &msg) override {
        spdlog::memory_buf_t formatted;
        spdlog::sinks::base_sink<Mutex>::formatter_->format(msg, formatted);

        Buffer.push_back({fmt::to_string(formatted), msg.level});

        if (m_autoScroll)
            m_scrollToBottom = true;
    }

    void flush_() override {
    }

    void DrawFilterButton(const char *label, spdlog::level::level_enum level, const ImVec4 &activeColor) {
        uint32_t levelBit = (1 << level);
        bool isEnabled = (m_logLevelFilter & levelBit);

        if (isEnabled) {
            ImGui::PushStyleColor(ImGuiCol_Button, activeColor);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
                                  ImVec4(activeColor.x + 0.1f, activeColor.y + 0.1f, activeColor.z + 0.1f,
                                         1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,
                                  ImVec4(activeColor.x - 0.1f, activeColor.y - 0.1f, activeColor.z - 0.1f,
                                         1.0f));
        } else {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
        }

        if (ImGui::Button(label)) m_logLevelFilter ^= levelBit;

        if (isEnabled) ImGui::PopStyleColor(3);
        else ImGui::PopStyleColor(1);

        ImGui::SameLine();
    }

    void DrawConsoleMessages() {
        ImGui::BeginChild("Console Messages", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);
        for (const auto &msg: Buffer) {
            if (!m_filter.PassFilter(msg.Message.c_str())) continue;
            if (!(m_logLevelFilter & (1 << msg.Level))) continue;
            ImVec4 color;
            bool hasColor = true;
            switch (msg.Level) {
                case spdlog::level::trace: color = ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
                    break;
                case spdlog::level::debug: color = ImVec4(0.0f, 0.5f, 1.0f, 1.0f);
                    break;
                case spdlog::level::info: color = ImVec4(0.0f, 1.0f, 0.0f, 1.0f);
                    break;
                case spdlog::level::warn: color = ImVec4(1.0f, 1.0f, 0.0f, 1.0f);
                    break;
                case spdlog::level::err: color = ImVec4(1.0f, 0.4f, 0.4f, 1.0f);
                    break;
                case spdlog::level::critical: color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                    break;
                default: hasColor = false;
            }

            if (hasColor) ImGui::PushStyleColor(ImGuiCol_Text, color);
            ImGui::TextUnformatted(msg.Message.c_str());
            if (hasColor) ImGui::PopStyleColor();
        }

        if (m_scrollToBottom && m_autoScroll) {
            ImGui::SetScrollHereY(1.0f);
            m_scrollToBottom = false;
        }

        ImGui::EndChild();
    }

    void DrawFilterToMessages() {
        m_filter.Draw("##Filter", 180.0f);
        ImGui::SameLine();
        if (ImGui::Button("Clear")) Buffer.clear();
        ImGui::SameLine();
        if (ImGui::Button("Copy")) ImGui::LogToClipboard();
        ImGui::SameLine();
        ImGui::Checkbox("Auto-scroll", &m_autoScroll);


        constexpr float buttonWidth = 286.f;
        constexpr float minWidthToDrawButtons = 400.f;
        const float rightOffset = ImGui::GetWindowWidth() - buttonWidth;
        if (rightOffset > ImGui::GetCursorPosX() + minWidthToDrawButtons) {
            ImGui::SameLine(rightOffset);

            DrawFilterButton("Trace", spdlog::level::trace, ImVec4(0.5f, 0.5f, 0.5f, 0.6f));
            DrawFilterButton("Debug", spdlog::level::debug, ImVec4(0.0f, 0.5f, 1.0f, 0.6f));
            DrawFilterButton("Info", spdlog::level::info, ImVec4(0.0f, 0.8f, 0.0f, 0.6f));
            DrawFilterButton("Warn", spdlog::level::warn, ImVec4(1.0f, 1.0f, 0.0f, 0.6f));
            DrawFilterButton("Error", spdlog::level::err, ImVec4(1.0f, 0.0f, 0.0f, 0.6f));
            DrawFilterButton("Crit", spdlog::level::critical, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));
            ImGui::NewLine();
        }
    }

    void OnImGuiRender() {
        constexpr float consoleHeight = 250;
        if (const float availHeight = ImGui::GetContentRegionAvail().y; availHeight > consoleHeight) {
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (availHeight - consoleHeight));
        }
        ImGui::BeginChild("Console", ImVec2(0, consoleHeight), true);

        DrawFilterToMessages();
        ImGui::Separator();
        DrawConsoleMessages();

        ImGui::EndChild();
    }
};
