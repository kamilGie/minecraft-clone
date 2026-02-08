#pragma once

#include <chrono>
#include <string>
#include <string_view>

#include "Common/Log/Log.h"

namespace Mc::Utils {
    class Timer {
    public:
        explicit Timer(std::string_view name)
            : m_name(name), m_startTime(std::chrono::high_resolution_clock::now()) {
        }

        ~Timer() {
            if (!m_stopped)
                Stop();
        }

        void Stop() {
            const auto endTime = std::chrono::high_resolution_clock::now();
            const std::chrono::duration<float, std::milli> duration = endTime - m_startTime;
            m_stopped = true;
            LOG_TRACE("[TIMER] '{}' took {:.3f}ms", m_name, duration.count());
        }

    private:
        std::string_view m_name;
        std::chrono::time_point<std::chrono::high_resolution_clock> m_startTime;
        bool m_stopped = false;
    };
}
