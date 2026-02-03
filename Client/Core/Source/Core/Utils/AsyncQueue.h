#pragma once
#include <mutex>
#include <queue>

template <typename T>
class AsyncQueue {
    std::mutex m_mutex;
    std::queue<T> m_queue;

public:
    void Push(T value) {
        std::lock_guard lock(m_mutex);
        m_queue.push(std::move(value));
    }

    std::vector<T> PopAll() {
        std::vector<T> outputList;
        std::queue<T> localQueue;
        {
            std::lock_guard lock(m_mutex);
            if (m_queue.empty()) return outputList;
            std::swap(m_queue, localQueue);
        }
        while (!localQueue.empty()) {
            outputList.push_back(std::move(localQueue.front()));
            localQueue.pop();
        }
        return outputList;
    }

    void MoveAllTo(std::vector<T>& outputList) {
        std::queue<T> localQueue;
        {
            std::lock_guard lock(m_mutex);
            if (m_queue.empty()) return;
            std::swap(m_queue, localQueue);
        }
        while (!localQueue.empty()) {
            outputList.push_back(std::move(localQueue.front()));
            localQueue.pop();
        }
    }

    bool Empty() {
        std::lock_guard lock(m_mutex);
        return m_queue.empty();
    }
};