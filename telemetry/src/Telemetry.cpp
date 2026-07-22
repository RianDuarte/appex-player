#include "telemetry/Telemetry.hpp"
#include <algorithm>

namespace appex {

Telemetry::Telemetry() {
    m_startTime = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

Telemetry::~Telemetry() { Shutdown(); }

bool Telemetry::Initialize() { m_initialized = true; return true; }
void Telemetry::Shutdown() { m_initialized = false; }

void Telemetry::RecordCounter(const std::string& name, int64_t value) {
    auto& c = m_counters[name];
    c.value = value;
    c.min = std::min(c.min, value);
    c.max = std::max(c.max, value);
    c.count++;
}

void Telemetry::RecordTiming(const std::string& name, uint64_t microseconds) {
    auto& c = m_counters[name];
    c.value = static_cast<int64_t>(microseconds);
    c.min = std::min(c.min, static_cast<int64_t>(microseconds));
    c.max = std::max(c.max, static_cast<int64_t>(microseconds));
    c.count++;
}

void Telemetry::RecordEvent(const std::string& name) {
    auto& c = m_counters[name];
    c.value++;
    c.count++;
}

TelemetrySnapshot Telemetry::GetSnapshot() const {
    TelemetrySnapshot snap;
    snap.uptimeMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count() - m_startTime;
    for (auto& [k, v] : m_counters) {
        snap.counters[k] = v.value;
    }
    return snap;
}

void Telemetry::Reset() {
    m_counters.clear();
}

} // namespace appex
