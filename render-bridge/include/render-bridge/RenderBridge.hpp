#pragma once
#include "engine-core/modules/IRenderBridge.hpp"

namespace appex {

class RenderBridge : public IRenderBridge {
public:
    RenderBridge();
    ~RenderBridge() override;

    bool Initialize(const RenderConfig& config) override;
    void Shutdown() override;

    bool AttachWindow(uint64_t windowHandle) override;
    bool DetachWindow() override;
    bool SetFullscreen(bool fullscreen) override;
    bool Resize(uint32_t width, uint32_t height) override;

    void SetTargetFps(uint32_t fps) override;
    void SetVsync(bool enabled) override;
    void SetLowLatencyMode(bool enabled) override;

    void StartRendering() override;
    void StopRendering() override;

    void PresentFrame(const FrameBuffer& buffer) override;
    void SetFrameBufferSource(IFrameBufferSource* source) override;

    void ShowOverlay(bool show) override;
    RenderStats GetStats() const override;
};

} // namespace appex
