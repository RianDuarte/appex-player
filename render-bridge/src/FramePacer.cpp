#include "render-bridge/FramePacer.hpp"

namespace appex {

FramePacer::FramePacer() = default;
FramePacer::~FramePacer() = default;

void FramePacer::SetTargetFps(uint32_t fps) {
    m_targetFps = fps;
    m_frameInterval = 1000.0 / fps;
}

void FramePacer::SetVsync(bool enabled) { m_vsync = enabled; }
void FramePacer::SetLowLatencyMode(bool enabled) { m_lowLatency = enabled; }
void FramePacer::WaitForFrame() {}

} // namespace appex
