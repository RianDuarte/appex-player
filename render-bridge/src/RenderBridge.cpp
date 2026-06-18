#include "render-bridge/RenderBridge.hpp"

namespace appex {

RenderBridge::RenderBridge() = default;
RenderBridge::~RenderBridge() = default;

bool RenderBridge::Initialize(const RenderConfig&) { return true; }
void RenderBridge::Shutdown() {}
bool RenderBridge::AttachWindow(uint64_t) { return true; }
bool RenderBridge::DetachWindow() { return true; }
bool RenderBridge::SetFullscreen(bool) { return true; }
bool RenderBridge::Resize(uint32_t, uint32_t) { return true; }
void RenderBridge::SetTargetFps(uint32_t) {}
void RenderBridge::SetVsync(bool) {}
void RenderBridge::SetLowLatencyMode(bool) {}
void RenderBridge::StartRendering() {}
void RenderBridge::StopRendering() {}
void RenderBridge::PresentFrame(const FrameBuffer&) {}
void RenderBridge::SetFrameBufferSource(IFrameBufferSource*) {}
void RenderBridge::ShowOverlay(bool) {}
RenderStats RenderBridge::GetStats() const { return {}; }

} // namespace appex
