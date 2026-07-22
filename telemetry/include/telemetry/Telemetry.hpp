#pragma once
#include "engine-core/Types.hpp"
#include "engine-core/modules/ITelemetry.hpp"
#include <string>
#include <unordered_map>
#include <chrono>

namespace appex {

class Telemetry : public ITelemetry {
public:
    Telemetry();
    ~Telemetry();

    bool Initialize();
    void Shutdown();

    // Record a counter value
    void RecordCounter(const std::string& name, int64_t value);
    // Record a timing sample (in microseconds)
    void RecordTiming(const std::string& name, uint64_t microseconds);
    // Record an event occurrence
    void RecordEvent(const std::string& name);
    // Get current snapshot
    TelemetrySnapshot GetSnapshot() const;
    // Reset all counters
    void Reset();

private:
    struct Counter {
        int64_t value = 0;
        int64_t min = INT64_MAX;
        int64_t max = INT64_MIN;
        uint64_t count = 0;
    };

    std::unordered_map<std::string, Counter> m_counters;
    uint64_t m_startTime = 0;
    bool m_initialized = false;
};

} // namespace appex
