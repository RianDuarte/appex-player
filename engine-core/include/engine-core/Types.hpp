#pragma once
#include <cstdint>
#include <string>
#include <chrono>
#include <functional>

namespace appex {

using Byte = uint8_t;
using Word = uint16_t;
using Dword = uint32_t;
using Qword = uint64_t;

enum class LogLevel {
    TRACE, DEBUG, INFO, WARN, ERROR, CRITICAL, OFF
};

enum class GraphicsApi {
    VULKAN, DX12
};

enum class WindowMode {
    WINDOWED, BORDERLESS, FULLSCREEN
};

enum class PollingRate {
    _125HZ, _500HZ, _1000HZ, _2000HZ, _4000HZ, _8000HZ
};

enum class AntiJitterLevel {
    OFF, LOW, MEDIUM, HIGH, MAX
};

enum class PerformanceMode {
    BALANCED, PERFORMANCE, MAX_PERFORMANCE, POWER_SAVE
};

enum class VmState {
    UNINITIALIZED,
    CREATED,
    BOOTING,
    RUNNING,
    PAUSED,
    STOPPING,
    STOPPED,
    CRASHED,
    ERROR
};

struct VmConfig {
    uint32_t cpuCount = 4;
    uint64_t ramMB = 4096;
    std::string kernelPath;
    std::string ramdiskPath;
    std::string systemImagePath;
    std::string userdataImagePath;
    bool enableNetwork = true;
    bool enableAudio = true;
    bool enableGpu = true;
    bool enableInput = true;
};

struct VmInfo {
    VmState state = VmState::UNINITIALIZED;
    uint32_t cpuCount = 0;
    uint64_t ramMB = 0;
    uint64_t ramUsedMB = 0;
    double hostCpuUsage = 0.0;
    uint64_t uptimeMs = 0;
    bool agentConnected = false;
};

struct RenderConfig {
    GraphicsApi api = GraphicsApi::VULKAN;
    uint32_t targetFps = 60;
    bool vsync = true;
    bool lowLatency = true;
    uint32_t width = 1280;
    uint32_t height = 720;
    WindowMode windowMode = WindowMode::BORDERLESS;
};

struct InputConfig {
    PollingRate pollingRate = PollingRate::_1000HZ;
    double sensitivity = 50.0;
    bool smoothing = false;
    bool acceleration = false;
    AntiJitterLevel antiJitter = AntiJitterLevel::MEDIUM;
    bool rawInputSink = true;
    bool captureMouse = true;
    bool captureKeyboard = true;
};

enum class InputEventType {
    MOUSE_MOVE,
    MOUSE_BUTTON,
    KEY_DOWN,
    KEY_UP
};

struct InputEvent {
    InputEventType type;
    union {
        struct { int dx, dy; uint32_t buttons; } mouse;
        struct { uint16_t scancode; uint16_t vkey; uint16_t modifiers; } key;
    };
};

using InputCallback = std::function<void(const InputEvent&)>;

struct TelemetrySnapshot {
    double fps = 0.0;
    double frametimeMs = 0.0;
    double frametime1pctLow = 0.0;
    double frametime01pctLow = 0.0;
    double inputLatencyMs = 0.0;
    double hostCpuUsage = 0.0;
    double hostGpuUsage = 0.0;
    double hostRamUsageGB = 0.0;
    double guestCpuUsage = 0.0;
    double guestRamUsageGB = 0.0;
    double temperatureCelsius = 0.0;
};

} // namespace appex
