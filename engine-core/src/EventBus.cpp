#include "engine-core/EventBus.hpp"
#include <algorithm>

namespace appex {

EventBus::EventBus() = default;
EventBus::~EventBus() = default;

void EventBus::Publish(const Event& event) {
    // Use a deferred queue approach: collect matching handlers, then invoke outside lock.
    // This prevents deadlocks from reentrant calls to Subscribe/Unsubscribe/Publish.
    std::vector<EventCallback> callbacks;
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        for (auto& handler : m_handlers) {
            if (handler.type == event.type) {
                callbacks.push_back(handler.callback);
            }
        }
    }
    // Invoke callbacks without holding the lock
    for (auto& cb : callbacks) {
        if (cb) cb(event);
    }
}

SubscriptionHandle EventBus::Subscribe(SystemEvent type, EventCallback cb) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto id = m_nextId++;
    m_handlers.push_back({ id, type, std::move(cb) });
    return id;
}

void EventBus::Unsubscribe(SubscriptionHandle handle) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    std::erase_if(m_handlers, [handle](const Handler& h) {
        return h.id == handle;
    });
}

} // namespace appex
