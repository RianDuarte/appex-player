#pragma once
#include "engine-core/Types.hpp"
#include <cstdint>
#include <functional>

namespace appex {

struct FrameBuffer {
    void* data = nullptr;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t stride = 0;
    uint32_t format = 0; // 0=RGBX, 1=RGBA
    uint64_t timestamp = 0;
};

struct RenderStats {
    double fps = 0.0;
    double frametimeMs = 0.0;
    double frametime1pctLow = 0.0;
    double frametime01pctLow = 0.0;
    uint64_t framesRendered = 0;
    uint64_t framesDropped = 0;
};

class IFrameBufferSource {
public:
    virtual ~IFrameBufferSource() = default;
    virtual bool AcquireBuffer(FrameBuffer** buffer) = 0;
    virtual void ReleaseBuffer(FrameBuffer* buffer) = 0;
};

class IRenderBridge {
public:
    virtual ~IRenderBridge() = default;

    virtual bool Initialize(const RenderConfig& config) = 0;
    virtual void Shutdown() = 0;

    virtual bool AttachWindow(uint64_t windowHandle) = 0;
    virtual bool DetachWindow() = 0;
    virtual bool SetFullscreen(bool fullscreen) = 0;
    virtual bool Resize(uint32_t width, uint32_t height) = 0;

    virtual void SetTargetFps(uint32_t fps) = 0;
    virtual void SetVsync(bool enabled) = 0;
    virtual void SetLowLatencyMode(bool enabled) = 0;

    virtual void StartRendering() = 0;
    virtual void StopRendering() = 0;

    virtual void PresentFrame(const FrameBuffer& buffer) = 0;
    virtual void SetFrameBufferSource(IFrameBufferSource* source) = 0;

    virtual void ShowOverlay(bool show) = 0;
    virtual RenderStats GetStats() const = 0;
};

} // namespace appex
