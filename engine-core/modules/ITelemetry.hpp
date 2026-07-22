#pragma once
#include "engine-core/Types.hpp"
#include <string>

namespace appex {

class ITelemetry {
public:
    virtual ~ITelemetry() = default;
    virtual bool Initialize() = 0;
    virtual void Shutdown() = 0;
    virtual void RecordCounter(const std::string& name, int64_t value) = 0;
    virtual void RecordTiming(const std::string& name, uint64_t microseconds) = 0;
    virtual void RecordEvent(const std::string& name) = 0;
    virtual TelemetrySnapshot GetSnapshot() const = 0;
    virtual void Reset() = 0;
};

} // namespace appex
