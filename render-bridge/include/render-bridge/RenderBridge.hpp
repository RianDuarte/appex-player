#pragma once
#include "engine-core/modules/IRenderBridge.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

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

private:
    HWND m_hwnd = nullptr;
    HDC  m_hdcWindow = nullptr;
    HDC  m_hdcMem = nullptr;
    HBITMAP m_hBitmap = nullptr;
    uint32_t m_fbWidth = 0;
    uint32_t m_fbHeight = 0;
    uint32_t m_targetFps = 60;
    uint32_t m_frameCount = 0;
    uint64_t m_lastPresentTime = 0;
    bool m_rendering = false;
    bool m_initialized = false;
    bool m_vsyncEnabled = false;
    bool m_lowLatency = false;
    bool m_overlayVisible = false;
    IFrameBufferSource* m_source = nullptr;
    RenderConfig m_config{};
};

} // namespace appex
