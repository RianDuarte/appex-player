# APPEXPlayer — API entre Módulos

## Convenções

- **engine-core → Módulo**: `I[NomeMódulo]` (interface C++ abstrata)
- **Módulo → engine-core**: Callback registrado via `EventBus`
- **launcher-ui → engine-core**: JSON sobre Named Pipe
- **engine-core → launcher-ui**: Eventos JSON sobre Named Pipe
- **engine-core → android-agent**: Protocol Buffers sobre virtio-serial
- **android-agent → engine-core**: Protocol Buffers sobre virtio-serial

---

## engine-core → vm-manager (IVmManager)

```cpp
class IVmManager {
public:
    virtual ~IVmManager() = default;

    // Lifecycle
    virtual bool Initialize(const VmConfig& config) = 0;
    virtual void Shutdown() = 0;

    // VM Control
    virtual bool CreateVm() = 0;
    virtual bool Boot() = 0;
    virtual bool ShutdownVm() = 0;
    virtual bool Reset() = 0;

    // State
    virtual VmState GetState() const = 0;
    virtual VmInfo GetInfo() const = 0;

    // CPU
    virtual bool SetCpuCount(uint32_t count) = 0;
    virtual bool SetCpuAffinity(uint32_t vcpu_index, uint32_t host_cpu_mask) = 0;

    // Memory
    virtual bool SetRamSize(uint64_t mb) = 0;

    // Devices
    virtual IVirtioDevice* GetDevice(VirtioDeviceType type) = 0;

    // Snapshots
    virtual bool CreateSnapshot(const std::string& name) = 0;
    virtual bool RestoreSnapshot(const std::string& name) = 0;
    virtual std::vector<std::string> ListSnapshots() = 0;

    // Events
    using CrashCallback = std::function<void(const CrashInfo&)>;
    using StateChangeCallback = std::function<void(VmState, VmState)>;
    virtual void SetCrashCallback(CrashCallback cb) = 0;
    virtual void SetStateChangeCallback(StateChangeCallback cb) = 0;
};

struct VmConfig {
    uint32_t cpu_count = 4;
    uint64_t ram_mb = 4096;
    std::string kernel_path;
    std::string ramdisk_path;
    std::string system_image_path;
    std::string userdata_image_path;
    bool enable_network = true;
    bool enable_audio = true;
    bool enable_gpu = true;
    bool enable_input = true;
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

struct VmInfo {
    VmState state;
    uint32_t cpu_count;
    uint64_t ram_mb;
    uint64_t ram_used_mb;
    double host_cpu_usage;
    uint64_t uptime_ms;
    bool agent_connected;
};
```

---

## engine-core → render-bridge (IRenderBridge)

```cpp
class IRenderBridge {
public:
    virtual ~IRenderBridge() = default;

    // Lifecycle
    virtual bool Initialize(const RenderConfig& config) = 0;
    virtual void Shutdown() = 0;

    // Window
    virtual bool AttachWindow(uint64_t window_handle) = 0;
    virtual bool DetachWindow() = 0;
    virtual bool SetFullscreen(bool fullscreen) = 0;
    virtual bool Resize(uint32_t width, uint32_t height) = 0;

    // Frame Control
    virtual void SetTargetFps(uint32_t fps) = 0;
    virtual void SetVsync(bool enabled) = 0;
    virtual void SetLowLatencyMode(bool enabled) = 0;

    // Render Loop
    virtual void StartRendering() = 0;
    virtual void StopRendering() = 0;

    // Frame Buffer (from VM)
    virtual void PresentFrame(const FrameBuffer& buffer) = 0;
    virtual void SetFrameBufferSource(IFrameBufferSource* source) = 0;

    // Overlay
    virtual void ShowOverlay(bool show) = 0;
    virtual void SetOverlayData(const OverlayData& data) = 0;

    // Performance
    virtual RenderStats GetStats() const = 0;
};

struct RenderConfig {
    GraphicsApi api = GraphicsApi::VULKAN;  // VULKAN or DX12
    uint32_t target_fps = 60;
    bool vsync = true;
    bool low_latency = true;
    uint32_t width = 1280;
    uint32_t height = 720;
    WindowMode window_mode = WindowMode::BORDERLESS;
};

enum class GraphicsApi { VULKAN, DX12 };
enum class WindowMode { WINDOWED, BORDERLESS, FULLSCREEN };

struct FrameBuffer {
    void* data;
    uint32_t width;
    uint32_t height;
    uint32_t stride;
    PixelFormat format;  // RGBX, RGBA, etc.
    uint64_t timestamp;  // QPC
    bool is_dirty;
};

class IFrameBufferSource {
public:
    virtual bool AcquireBuffer(FrameBuffer** buffer) = 0;
    virtual void ReleaseBuffer(FrameBuffer* buffer) = 0;
};

struct OverlayData {
    double fps;
    double frametime_ms;
    double frametime_1pct_low;
    double frametime_01pct_low;
    double input_latency_ms;
    double host_cpu_usage;
    double host_gpu_usage;
    double host_ram_usage_gb;
    double guest_cpu_usage;
    double guest_ram_usage_gb;
    double temperature_celsius;
};

struct RenderStats {
    double fps;
    double frametime_ms;
    double frametime_1pct_low;
    double frametime_01pct_low;
    uint64_t frames_rendered;
    uint64_t frames_dropped;
};
```

---

## engine-core → input-engine (IInputEngine)

```cpp
class IInputEngine {
public:
    virtual ~IInputEngine() = default;

    // Lifecycle
    virtual bool Initialize(const InputConfig& config) = 0;
    virtual void Shutdown() = 0;

    // Capture
    virtual void StartCapture() = 0;
    virtual void StopCapture() = 0;

    // Mouse
    virtual void SetPollingRate(PollingRate rate) = 0;
    virtual void SetSensitivity(double sensitivity) = 0;
    virtual void SetSmoothing(bool enabled) = 0;
    virtual void SetAcceleration(bool enabled) = 0;
    virtual void SetAntiJitter(AntiJitterLevel level) = 0;
    virtual void SetSensitivityCurve(const SensitivityCurve& curve) = 0;

    // Keymapper
    virtual void SetKeymapperProfile(const KeymapperProfile& profile) = 0;
    virtual KeymapperProfile GetCurrentKeymapperProfile() const = 0;
    virtual void EnableKeymapper(bool enabled) = 0;

    // Gestures
    virtual void SetGestureMapping(const std::vector<GestureMapping>& mappings) = 0;

    // Input Profiles
    virtual bool SaveInputProfile(const std::string& name) = 0;
    virtual bool LoadInputProfile(const std::string& name) = 0;
    virtual std::vector<std::string> ListInputProfiles() = 0;

    // Events
    using InputEventCallback = std::function<void(const InputEvent&)>;
    virtual void SetInputEventCallback(InputEventCallback cb) = 0;

    // Stats
    virtual InputStats GetStats() const = 0;
};

struct InputConfig {
    PollingRate polling_rate = PollingRate::_1000HZ;
    double sensitivity = 50.0;
    bool smoothing = false;
    bool acceleration = false;
    AntiJitterLevel anti_jitter = AntiJitterLevel::MEDIUM;
    bool raw_input_sink = true;  // RIDEV_INPUTSINK
    bool capture_mouse = true;
    bool capture_keyboard = true;
};

enum class PollingRate { _125HZ, _500HZ, _1000HZ, _2000HZ, _4000HZ, _8000HZ };
enum class AntiJitterLevel { OFF, LOW, MEDIUM, HIGH, MAX };

struct SensitivityCurve {
    CurveType type = CurveType::LINEAR;
    // For CUSTOM type:
    std::vector<ControlPoint> control_points;
};

enum class CurveType { LINEAR, EXPONENTIAL, LOGARITHMIC, CUSTOM };

struct ControlPoint {
    double input;   // 0.0 - 1.0
    double output;  // 0.0 - 1.0
};

struct InputEvent {
    InputEventType type;  // MOUSE_MOVE, MOUSE_BUTTON, KEY, TOUCH
    union {
        MouseMoveEvent mouse_move;
        MouseButtonEvent mouse_button;
        KeyEvent key;
        TouchEvent touch;
    };
    uint64_t timestamp_qpc;
    uint64_t timestamp_us;
};

struct TouchEvent {
    uint32_t slot;      // 0-9 (multitouch)
    int32_t x;          // coordenada absoluta X na resolução Android
    int32_t y;          // coordenada absoluta Y na resolução Android
    bool down;
    float pressure;     // 0.0 - 1.0
};

struct KeymapperProfile {
    std::string name;
    std::vector<KeyMapping> mappings;
};

struct KeyMapping {
    uint32_t host_key;                              // VK_ code
    TouchAction action;                             // TAP, HOLD, DRAG, MACRO
    uint32_t guest_x, guest_y;                      // posição alvo no Android
    bool is_two_finger = false;                     // se ativa 2o slot
    std::vector<MacroStep> macro_steps;             // para ações macro
};

struct InputStats {
    double polling_rate_hz;
    double input_latency_ms;
    uint64_t events_per_second;
    uint64_t events_dropped;
};
```

---

## engine-core → profile-manager (IProfileManager)

```cpp
class IProfileManager {
public:
    virtual ~IProfileManager() = default;

    virtual bool Initialize() = 0;
    virtual void Shutdown() = 0;

    // Game Profiles
    virtual bool CreateGameProfile(const std::string& game_name, const GameProfile& profile) = 0;
    virtual bool UpdateGameProfile(const std::string& game_name, const GameProfile& profile) = 0;
    virtual bool DeleteGameProfile(const std::string& game_name) = 0;
    virtual GameProfile GetGameProfile(const std::string& game_name) const = 0;
    virtual std::vector<std::string> ListGameProfiles() const = 0;
    virtual bool ApplyGameProfile(const std::string& game_name) = 0;

    // Free Fire Profile
    virtual GameProfile GetFreeFireProfile() const = 0;
    virtual bool ApplyFreeFireProfile() = 0;

    // Export/Import
    virtual bool ExportProfile(const std::string& game_name, const std::string& filepath) = 0;
    virtual bool ImportProfile(const std::string& filepath) = 0;

    // Backup
    virtual bool CreateBackup(const std::string& path) = 0;
    virtual bool RestoreBackup(const std::string& path) = 0;

    // Events
    using ProfileChangeCallback = std::function<void(const std::string& game_name)>;
    virtual void SetProfileChangeCallback(ProfileChangeCallback cb) = 0;
};

struct GameProfile {
    std::string game_name;
    uint32_t resolution_width = 1600;
    uint32_t resolution_height = 720;
    uint32_t dpi = 320;
    uint32_t cpu_cores = 4;
    uint64_t ram_mb = 4096;
    GraphicsApi graphics_api = GraphicsApi::VULKAN;
    uint32_t target_fps = 60;
    bool vsync = true;
    PollingRate mouse_polling_rate = PollingRate::_1000HZ;
    double mouse_sensitivity = 50.0;
    AntiJitterLevel anti_jitter = AntiJitterLevel::MEDIUM;
    bool mouse_smoothing = false;
    std::string keymapper_profile_name;
    bool apply_performance_tweaks = true;
};
```

---

## engine-core → telemetry (ITelemetry)

```cpp
class ITelemetry {
public:
    virtual ~ITelemetry() = default;

    virtual bool Initialize() = 0;
    virtual void Shutdown() = 0;

    virtual void Start() = 0;
    virtual void Stop() = 0;

    // Metrics
    virtual TelemetrySnapshot GetSnapshot() const = 0;
    virtual TelemetryHistory GetHistory(uint32_t last_seconds) const = 0;

    // Real-time
    virtual void Subscribe(TelemetryMetric metric, TelemetryCallback cb) = 0;
    virtual void Unsubscribe(TelemetryMetric metric) = 0;

    // Export
    virtual bool ExportCsv(const std::string& filepath) = 0;
    virtual bool ExportJson(const std::string& filepath) = 0;

    // Config
    virtual void SetCollectionInterval(TelemetryMetric metric, uint32_t interval_ms) = 0;
};

enum class TelemetryMetric {
    FPS,
    FRAMETIME,
    FRAMETIME_1PCT_LOW,
    FRAMETIME_01PCT_LOW,
    INPUT_LATENCY,
    HOST_CPU_USAGE,
    HOST_GPU_USAGE,
    HOST_RAM_USAGE,
    HOST_TEMPERATURE,
    GUEST_CPU_USAGE,
    GUEST_RAM_USAGE,
    GUEST_FPS,
    GUEST_FRAMETIME,
    VM_CPU_USAGE
};

struct TelemetrySnapshot {
    FpsData fps;
    FrametimeData frametime;
    LatencyData latency;
    HostResource host;
    GuestResource guest;
    VmResource vm;
};

using TelemetryCallback = std::function<void(const TelemetrySnapshot&)>;
```

---

## engine-core ↔ android-agent (Protocol Buffers)

```protobuf
// agent.proto

syntax = "proto3";

package appex.agent;

// → Host → Agent (comandos)
message HostCommand {
    oneof command {
        Ping ping = 1;
        InjectTouch inject_touch = 2;
        InjectKey inject_key = 3;
        InstallApk install_apk = 4;
        SetConfig set_config = 5;
        ExecuteShell execute_shell = 6;
        LaunchApp launch_app = 7;
        SetPerformanceMode set_performance_mode = 8;
        SetResolution set_resolution = 9;
    }
}

message Ping {
    uint64 timestamp = 1;
}

message InjectTouch {
    uint32 slot = 1;
    uint32 x = 2;
    uint32 y = 3;
    bool down = 4;
    float pressure = 5;
}

message InjectKey {
    uint32 keycode = 1;
    bool down = 2;
}

message InstallApk {
    string apk_path = 1; // path inside Android
    bool allow_downgrade = 2;
}

message SetConfig {
    string key = 1;
    string value = 2;
}

message ExecuteShell {
    string command = 1;
}

message LaunchApp {
    string package_name = 1;
}

message SetPerformanceMode {
    PerformanceMode mode = 1;
}

enum PerformanceMode {
    BALANCED = 0;
    PERFORMANCE = 1;
    MAX_PERFORMANCE = 2;
    POWER_SAVE = 3;
}

message SetResolution {
    uint32 width = 1;
    uint32 height = 2;
    uint32 dpi = 3;
}

// ← Agent → Host (eventos)
message AgentEvent {
    oneof event {
        Pong pong = 1;
        TelemetryData telemetry = 2;
        ApkInstallProgress apk_progress = 3;
        ShellResult shell_result = 4;
        AgentState state = 5;
        Error error = 6;
    }
}

message Pong {
    uint64 timestamp = 1;
    uint64 agent_uptime_ms = 2;
}

message TelemetryData {
    double fps = 1;
    double frametime_ms = 2;
    double cpu_usage_percent = 3;
    double ram_usage_mb = 4;
    double gpu_usage_percent = 5;
    double temperature_celsius = 6;
    uint64 total_ram_mb = 7;
    uint32 running_processes = 8;
}

message ApkInstallProgress {
    enum State {
        PENDING = 0;
        INSTALLING = 1;
        SUCCESS = 2;
        FAILED = 3;
    }
    State state = 1;
    uint32 progress_percent = 2;
    string error_message = 3;
}

message ShellResult {
    string stdout = 1;
    string stderr = 2;
    int32 exit_code = 3;
}

message AgentState {
    enum State {
        STARTING = 0;
        READY = 1;
        BUSY = 2;
        ERROR = 3;
        SHUTTING_DOWN = 4;
    }
    State state = 1;
}

message Error {
    uint32 code = 1;
    string message = 2;
}
```

---

## launcher-ui ↔ engine-core (Named Pipe IPC — JSON)

### Comandos (UI → Core)

```json
{
    "command": "start_vm",
    "params": {
        "config": "free_fire",
        "resolution": "1600x720",
        "cpu_cores": 4,
        "ram_mb": 4096
    }
}

{
    "command": "stop_vm",
    "params": {}
}

{
    "command": "install_apk",
    "params": {
        "filepath": "C:\\Users\\...\\game.apk"
    }
}

{
    "command": "set_settings",
    "params": {
        "graphics_api": "vulkan",
        "target_fps": 90,
        "vsync": false
    }
}

{
    "command": "apply_profile",
    "params": {
        "profile_name": "Free Fire"
    }
}

{
    "command": "get_telemetry",
    "params": {}
}

{
    "command": "save_keymapper_profile",
    "params": {
        "name": "Free Fire Default",
        "mappings": [...]
    }
}
```

### Eventos (Core → UI)

```json
{
    "event": "vm_state_changed",
    "data": {
        "old_state": "BOOTING",
        "new_state": "RUNNING"
    }
}

{
    "event": "telemetry_update",
    "data": {
        "fps": 89.5,
        "frametime_ms": 11.2,
        "input_latency_ms": 4.1,
        "host_cpu_usage": 23.5,
        "host_ram_usage_gb": 6.2,
        "guest_cpu_usage": 35.0
    }
}

{
    "event": "error",
    "data": {
        "code": 1001,
        "message": "Failed to initialize WHPX",
        "module": "vm-manager"
    }
}

{
    "event": "boot_progress",
    "data": {
        "stage": "loading_kernel",
        "progress": 30
    }
}

{
    "event": "agent_status",
    "data": {
        "connected": true,
        "state": "READY"
    }
}
```

---

## engine-core → EventBus (Eventos Internos)

```cpp
enum class SystemEvent {
    // VM
    VM_STATE_CHANGED,
    VM_CRASH,
    VM_BOOT_PROGRESS,

    // Render
    RENDER_STATS_UPDATED,
    RENDER_RESIZED,

    // Input
    INPUT_EVENT,
    INPUT_PROFILE_CHANGED,

    // Agent
    AGENT_CONNECTED,
    AGENT_DISCONNECTED,
    AGENT_TELEMETRY,
    AGENT_ERROR,

    // Profile
    PROFILE_APPLIED,
    PROFILE_CHANGED,

    // Telemetry
    TELEMETRY_SNAPSHOT,

    // System
    ENGINE_SHUTDOWN,
    CONFIG_CHANGED,
    ERROR
};

struct Event {
    SystemEvent type;
    std::chrono::system_clock::time_point timestamp;
    std::any data;
};

class IEventBus {
public:
    virtual void Publish(const Event& event) = 0;
    virtual SubscriptionHandle Subscribe(SystemEvent type, EventCallback cb) = 0;
    virtual void Unsubscribe(SubscriptionHandle handle) = 0;
};
```
