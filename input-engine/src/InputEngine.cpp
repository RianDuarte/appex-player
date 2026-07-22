#include "input-engine/InputEngine.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <hidusage.h>

namespace appex {

InputEngine::InputEngine() = default;
InputEngine::~InputEngine() { Shutdown(); }

bool InputEngine::Initialize(const InputConfig& config) {
    m_config = config;
    m_initialized = true;
    return true;
}

void InputEngine::Shutdown() {
    StopCapture();
    m_initialized = false;
}

void InputEngine::StartCapture() {
    if (!m_hwnd || !m_initialized) return;
    RAWINPUTDEVICE rid[2] = {};
    rid[0].usUsagePage = HID_USAGE_PAGE_GENERIC;
    rid[0].usUsage = HID_USAGE_GENERIC_MOUSE;
    rid[0].dwFlags = RIDEV_INPUTSINK;
    rid[0].hwndTarget = m_hwnd;
    rid[1].usUsagePage = HID_USAGE_PAGE_GENERIC;
    rid[1].usUsage = HID_USAGE_GENERIC_KEYBOARD;
    rid[1].dwFlags = RIDEV_INPUTSINK;
    rid[1].hwndTarget = m_hwnd;
    if (RegisterRawInputDevices(rid, 2, sizeof(RAWINPUTDEVICE))) {
        m_capturing = true;
    }
}

void InputEngine::StopCapture() {
    if (!m_hwnd) return;
    RAWINPUTDEVICE rid[2] = {};
    rid[0].usUsagePage = HID_USAGE_PAGE_GENERIC;
    rid[0].usUsage = HID_USAGE_GENERIC_MOUSE;
    rid[0].dwFlags = RIDEV_REMOVE;
    rid[1].usUsagePage = HID_USAGE_PAGE_GENERIC;
    rid[1].usUsage = HID_USAGE_GENERIC_KEYBOARD;
    rid[1].dwFlags = RIDEV_REMOVE;
    RegisterRawInputDevices(rid, 2, sizeof(RAWINPUTDEVICE));
    m_capturing = false;
}

void InputEngine::SetPollingRate(PollingRate) {}
void InputEngine::SetSensitivity(double) {}
void InputEngine::SetSmoothing(bool) {}
void InputEngine::SetAcceleration(bool) {}
void InputEngine::SetAntiJitter(AntiJitterLevel) {}

InputStats InputEngine::GetStats() const {
    InputStats s;
    s.eventsPerSecond = m_eventCount;
    s.pollingRateHz = 1000.0;
    return s;
}

void InputEngine::SetInputEventCallback(InputEventCallback cb) {
    m_callback = std::move(cb);
}

void InputEngine::SetWindowHandle(uint64_t hwnd) {
    m_hwnd = reinterpret_cast<HWND>(hwnd);
}

void InputEngine::ProcessRawInput(uint64_t hRawInput) {
    if (!m_capturing || !m_callback) return;
    UINT size = 0;
    GetRawInputData(reinterpret_cast<HRAWINPUT>(hRawInput), RID_INPUT,
                    nullptr, &size, sizeof(RAWINPUTHEADER));
    if (size == 0) return;
    std::vector<uint8_t> buf(size);
    if (GetRawInputData(reinterpret_cast<HRAWINPUT>(hRawInput), RID_INPUT,
                        buf.data(), &size, sizeof(RAWINPUTHEADER)) != size)
        return;
    auto* raw = reinterpret_cast<RAWINPUT*>(buf.data());
    m_eventCount++;
    if (raw->header.dwType == RIM_TYPEMOUSE) {
        auto& mouse = raw->data.mouse;
        TouchEvent ev{};
        ev.x = mouse.lLastX;
        ev.y = mouse.lLastY;
        ev.down = (mouse.ulButtons & RI_MOUSE_LEFT_BUTTON_DOWN) != 0;
        m_callback(ev);
    }
}

} // namespace appex
