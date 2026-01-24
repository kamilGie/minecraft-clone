#pragma once

#ifdef ENABLE_LOGGING
#include <memory>

#include <spdlog/spdlog.h>
#include "LogFormatters.h"

#ifdef ENABLE_IMGUI
#include "../ImGui/ImGuiConsole.h"
#endif


class Log {
public:
    static void Init();

    static std::shared_ptr<spdlog::logger> &GetCoreLogger() { return s_CoreLogger; }
    static std::shared_ptr<spdlog::logger> &GetClientLogger() { return s_ClientLogger; }

#ifdef ENABLE_IMGUI
    static std::shared_ptr<ImGuiConsoleSink<std::mutex> > &GetImGuiSink() { return s_ImGuiSink; }

private:
    static std::shared_ptr<ImGuiConsoleSink<std::mutex> > s_ImGuiSink;
#endif

private:
    static std::shared_ptr<spdlog::logger> s_CoreLogger;
    static std::shared_ptr<spdlog::logger> s_ClientLogger;
};

#define CORE_TRACE(...)    ::Log::GetCoreLogger()->trace(__VA_ARGS__)
#define CORE_INFO(...)     ::Log::GetCoreLogger()->info(__VA_ARGS__)
#define CORE_WARN(...)     ::Log::GetCoreLogger()->warn(__VA_ARGS__)
#define CORE_ERROR(...)    ::Log::GetCoreLogger()->error(__VA_ARGS__)
#define CORE_FATAL(...)    ::Log::GetCoreLogger()->critical(__VA_ARGS__)

#define LOG_TRACE(...)     ::Log::GetClientLogger()->trace(__VA_ARGS__)
#define LOG_INFO(...)      ::Log::GetClientLogger()->info(__VA_ARGS__)
#define LOG_WARN(...)      ::Log::GetClientLogger()->warn(__VA_ARGS__)
#define LOG_ERROR(...)     ::Log::GetClientLogger()->error(__VA_ARGS__)
#define LOG_FATAL(...)     ::Log::GetClientLogger()->critical(__VA_ARGS__)

#else

class Log {
public:
    static void Init() {
    };
};

#define CORE_TRACE(...)    (void)0
#define CORE_INFO(...)     (void)0
#define CORE_WARN(...)     (void)0
#define CORE_ERROR(...)    (void)0
#define CORE_FATAL(...)    (void)0

#define LOG_TRACE(...)     (void)0
#define LOG_INFO(...)      (void)0
#define LOG_WARN(...)      (void)0
#define LOG_ERROR(...)     (void)0
#define LOG_FATAL(...)     (void)0
#endif
