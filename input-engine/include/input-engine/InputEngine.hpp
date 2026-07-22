#pragma once
#include "engine-core/Types.hpp"
#include "engine-core/modules/IInputEngine.hpp"
#include <functional>
#include <vector>
#include <cstdint>

struct HWND__;
typedef HWND__* HWND;

namespace appex {

class InputEngine : public IInputEngine {
public:
    InputEngine();
    ~InputEngine() override;

    bool Initialize(const InputConfig& config) override;
    void Shutdown() override;
    void StartCapture() override;
    void StopCapture() override;
    void SetPollingRate(PollingRate rate) override;
    void SetSensitivity(double sensitivity) override;
    void SetSmoothing(bool enabled) override;
    void SetAcceleration(bool enabled) override;
    void SetAntiJitter(AntiJitterLevel level) override;
    InputStats GetStats() const override;
    void SetInputEventCallback(InputEventCallback cb) override;

    void ProcessRawInput(uint64_t hRawInput);
    void SetWindowHandle(uint64_t hwnd);

private:
    HWND m_hwnd = nullptr;
    bool m_initialized = false;
    bool m_capturing = false;
    InputEventCallback m_callback;
    InputConfig m_config{};
    uint64_t m_eventCount = 0;
};

} // namespace appex
