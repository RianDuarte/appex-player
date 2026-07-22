#include "render-bridge/RenderBridge.hpp"
#include <Windows.h>
#include <cstring>

namespace appex {

RenderBridge::RenderBridge() = default;
RenderBridge::~RenderBridge() { Shutdown(); }

bool RenderBridge::Initialize(const RenderConfig& config) {
    m_config = config;
    m_initialized = true;
    return true;
}

void RenderBridge::Shutdown() {
    StopRendering();
    DetachWindow();
    m_initialized = false;
}

bool RenderBridge::AttachWindow(uint64_t windowHandle) {
    m_hwnd = reinterpret_cast<HWND>(windowHandle);
    if (m_hwnd && IsWindow(m_hwnd)) {
        m_hdcWindow = GetDC(m_hwnd);
        return m_hdcWindow != nullptr;
    }
    return false;
}

bool RenderBridge::DetachWindow() {
    if (m_hdcWindow && m_hwnd) {
        ReleaseDC(m_hwnd, m_hdcWindow);
        m_hdcWindow = nullptr;
    }
    if (m_hdcMem) {
        DeleteDC(m_hdcMem);
        m_hdcMem = nullptr;
    }
    if (m_hBitmap) {
        DeleteObject(m_hBitmap);
        m_hBitmap = nullptr;
    }
    m_hwnd = nullptr;
    return true;
}

bool RenderBridge::SetFullscreen(bool fullscreen) {
    if (!m_hwnd) return false;
    SetWindowLongW(m_hwnd, GWL_STYLE,
                   fullscreen ? WS_POPUP : WS_OVERLAPPEDWINDOW);
    if (fullscreen) {
        ShowWindow(m_hwnd, SW_MAXIMIZE);
    } else {
        ShowWindow(m_hwnd, SW_SHOW);
    }
    return true;
}

bool RenderBridge::Resize(uint32_t width, uint32_t height) {
    m_fbWidth = width;
    m_fbHeight = height;
    if (m_hBitmap) {
        DeleteObject(m_hBitmap);
        m_hBitmap = nullptr;
    }
    return true;
}

void RenderBridge::SetTargetFps(uint32_t fps) { m_targetFps = fps; }
void RenderBridge::SetVsync(bool enabled) { m_vsyncEnabled = enabled; }
void RenderBridge::SetLowLatencyMode(bool enabled) { m_lowLatency = enabled; }

void RenderBridge::StartRendering() { m_rendering = true; }
void RenderBridge::StopRendering() { m_rendering = false; }

void RenderBridge::PresentFrame(const FrameBuffer& buffer) {
    if (!m_hwnd || !m_hdcWindow || !buffer.data || buffer.size == 0)
        return;

    // Initialize bitmap on first frame
    if (!m_hBitmap) {
        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = static_cast<LONG>(buffer.width);
        bmi.bmiHeader.biHeight = -static_cast<LONG>(buffer.height); // top-down
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = static_cast<WORD>(buffer.bpp);
        bmi.bmiHeader.biCompression = BI_RGB;
        bmi.bmiHeader.biSizeImage = buffer.size;
        m_fbWidth = buffer.width;
        m_fbHeight = buffer.height;
        m_hdcMem = CreateCompatibleDC(m_hdcWindow);
        m_hBitmap = CreateDIBSection(m_hdcMem, &bmi, DIB_RGB_COLORS, nullptr, nullptr, 0);
        if (m_hBitmap) SelectObject(m_hdcMem, m_hBitmap);
    }

    if (m_hBitmap && buffer.data) {
        BITMAP bmp;
        GetObject(m_hBitmap, sizeof(bmp), &bmp);
        memcpy(bmp.bmBits, buffer.data, buffer.size);

        HDC dc = GetDC(m_hwnd);
        if (dc) {
            BitBlt(dc, 0, 0, static_cast<int>(m_fbWidth), static_cast<int>(m_fbHeight),
                   m_hdcMem, 0, 0, SRCCOPY);
            ReleaseDC(m_hwnd, dc);
        }
    }

    // Update stats
    m_frameCount++;
    m_lastPresentTime = GetTickCount64();
}

void RenderBridge::SetFrameBufferSource(IFrameBufferSource* source) {
    m_source = source;
}

void RenderBridge::ShowOverlay(bool show) { m_overlayVisible = show; }

RenderStats RenderBridge::GetStats() const {
    RenderStats stats;
    stats.fps = m_frameCount;
    stats.width = m_fbWidth;
    stats.height = m_fbHeight;
    stats.frameCount = m_frameCount;
    return stats;
}

} // namespace appex
