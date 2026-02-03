#pragma once

#include <string>
#include <concepts>

namespace Core {
    class EventTypeCounter {
    public:
        static int GetNextId() {
            static int counter = 0;
            return counter++;
        }
    };

    template<typename>
    int GetEventStaticId() {
        static int id = EventTypeCounter::GetNextId();
        return id;
    }

#define EVENT_CLASS_TYPE(type)  virtual int GetTypeId() const override { return Core::GetEventStaticId<type>(); } \
                                static int GetStaticId() { return Core::GetEventStaticId<type>(); } \
                                virtual const char* GetName() const override { return #type; }


    class Event {
    public:
        bool Handled = false;

        virtual ~Event() = default;

        [[nodiscard]] virtual int GetTypeId() const = 0;

        [[nodiscard]] virtual const char *GetName() const = 0;

        [[nodiscard]] virtual std::string ToString() const { return GetName(); }
    };


    template<typename T>
    concept IsEvent = std::derived_from<T, Event>;

    class EventDispatcher {
    public:
        EventDispatcher(Event &event)
            : m_Event(event) {
        }

        template<IsEvent T, typename Func>
        bool Dispatch(Func &&func) {
            if (m_Event.GetTypeId() == T::GetStaticId() && !m_Event.Handled) {
                m_Event.Handled = func(static_cast<T &>(m_Event));
                return true;
            }
            return false;
        }

    private:
        Event &m_Event;
    };
}
