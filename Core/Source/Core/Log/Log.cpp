#ifdef ENABLE_LOGGING

#include "Log.h"
#include "spdlog/sinks/stdout_color_sinks.h"
std::shared_ptr<spdlog::logger> Log::s_CoreLogger;
std::shared_ptr<spdlog::logger> Log::s_ClientLogger;
#ifdef ENABLE_IMGUI
std::shared_ptr<ImGuiConsoleSink<std::mutex> > Log::s_ImGuiSink;
#endif

void Log::Init() {
    std::vector<spdlog::sink_ptr> logSinks;

    logSinks.emplace_back(std::make_shared<spdlog::sinks::stdout_color_sink_mt>());
    logSinks[0]->set_pattern("[ %^%l%$ ] [%T] %n: %v");

#ifdef ENABLE_IMGUI
    s_ImGuiSink = std::make_shared<ImGuiConsoleSink<std::mutex> >();
    s_ImGuiSink->set_pattern("[%T] %n: %v");
    logSinks.emplace_back(s_ImGuiSink);
#endif


    s_CoreLogger = std::make_shared<spdlog::logger>("ENGINE", begin(logSinks), end(logSinks));
    spdlog::register_logger(s_CoreLogger);
    s_CoreLogger->set_level(spdlog::level::trace);
    s_CoreLogger->flush_on(spdlog::level::trace);

    s_ClientLogger = std::make_shared<spdlog::logger>("APP", begin(logSinks), end(logSinks));
    spdlog::register_logger(s_ClientLogger);
    s_ClientLogger->set_level(spdlog::level::trace);
    s_ClientLogger->flush_on(spdlog::level::trace);
}
#endif
