#pragma once
#include "engine-core/Types.hpp"
#include <string>
#include <vector>
#include <functional>
#include <cstdint>

namespace appex {

struct TouchEvent {
    uint32_t slot = 0;
    int32_t x = 0;
    int32_t y = 0;
    bool down = false;
    float pressure = 1.0f;
};

struct KeyEvent {
    uint32_t keyCode = 0;
    bool down = false;
};

struct InputStats {
    double pollingRateHz = 0.0;
    double inputLatencyMs = 0.0;
    uint64_t eventsPerSecond = 0;
    uint64_t eventsDropped = 0;
};

class IInputEngine {
public:
    virtual ~IInputEngine() = default;

    virtual bool Initialize(const InputConfig& config) = 0;
    virtual void Shutdown() = 0;

    virtual void StartCapture() = 0;
    virtual void StopCapture() = 0;

    virtual void SetPollingRate(PollingRate rate) = 0;
    virtual void SetSensitivity(double sensitivity) = 0;
    virtual void SetSmoothing(bool enabled) = 0;
    virtual void SetAcceleration(bool enabled) = 0;
    virtual void SetAntiJitter(AntiJitterLevel level) = 0;

    virtual InputStats GetStats() const = 0;

    using InputEventCallback = std::function<void(const TouchEvent&)>;
    virtual void SetInputEventCallback(InputEventCallback cb) = 0;
};

} // namespace appex
