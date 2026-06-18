#pragma once
#include <cstdint>

namespace appex {

class FramePacer {
public:
    FramePacer();
    ~FramePacer();

    void SetTargetFps(uint32_t fps);
    void SetVsync(bool enabled);
    void SetLowLatencyMode(bool enabled);

    void WaitForFrame();

private:
    uint32_t m_targetFps = 60;
    bool m_vsync = true;
    bool m_lowLatency = false;
    double m_frameInterval = 16.667;
};

} // namespace appex
