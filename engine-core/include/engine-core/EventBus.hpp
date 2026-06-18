#pragma once
#include "Types.hpp"
#include <any>
#include <functional>
#include <unordered_map>
#include <vector>
#include <memory>
#include <mutex>

namespace appex {

enum class SystemEvent {
    VM_STATE_CHANGED,
    VM_CRASH,
    VM_BOOT_PROGRESS,
    RENDER_STATS_UPDATED,
    RENDER_RESIZED,
    INPUT_EVENT,
    INPUT_PROFILE_CHANGED,
    AGENT_CONNECTED,
    AGENT_DISCONNECTED,
    AGENT_TELEMETRY,
    AGENT_ERROR,
    PROFILE_APPLIED,
    PROFILE_CHANGED,
    TELEMETRY_SNAPSHOT,
    ENGINE_SHUTDOWN,
    CONFIG_CHANGED,
    ERROR
};

struct Event {
    SystemEvent type;
    std::chrono::system_clock::time_point timestamp;
    std::any data;
};

using SubscriptionHandle = uint64_t;
using EventCallback = std::function<void(const Event&)>;

class IEventBus {
public:
    virtual ~IEventBus() = default;
    virtual void Publish(const Event& event) = 0;
    virtual SubscriptionHandle Subscribe(SystemEvent type, EventCallback cb) = 0;
    virtual void Unsubscribe(SubscriptionHandle handle) = 0;
};

class EventBus : public IEventBus {
public:
    EventBus();
    ~EventBus() override;

    void Publish(const Event& event) override;
    SubscriptionHandle Subscribe(SystemEvent type, EventCallback cb) override;
    void Unsubscribe(SubscriptionHandle handle) override;

private:
    struct Handler {
        SubscriptionHandle id;
        SystemEvent type;
        EventCallback callback;
    };

    std::vector<Handler> m_handlers;
    std::recursive_mutex m_mutex;
    SubscriptionHandle m_nextId = 1;
};

} // namespace appex
