#include "engine-core/ConfigManager.hpp"
#include <nlohmann/json.hpp>
#include <fstream>

using json = nlohmann::json;

namespace appex {

class ConfigManager::Impl {
public:
    json config;
    std::string filePath;

    void SetDefaults() {
        config = {
            {"vm", {
                {"cpu_count", 4},
                {"ram_mb", 4096},
                {"kernel_path", ""},
                {"ramdisk_path", ""},
                {"system_image_path", ""},
                {"enable_network", true},
                {"enable_audio", true},
                {"enable_gpu", true},
                {"enable_input", true}
            }},
            {"render", {
                {"api", "vulkan"},
                {"target_fps", 60},
                {"vsync", true},
                {"low_latency", true},
                {"width", 1280},
                {"height", 720},
                {"window_mode", "borderless"}
            }},
            {"input", {
                {"polling_rate", "1000hz"},
                {"sensitivity", 50.0},
                {"smoothing", false},
                {"acceleration", false},
                {"anti_jitter", "medium"},
                {"raw_input_sink", true}
            }}
        };
    }
};

ConfigManager::ConfigManager() : m_impl(std::make_unique<Impl>()) {}
ConfigManager::~ConfigManager() = default;

bool ConfigManager::Load(const std::string& filePath) {
    m_impl->filePath = filePath;
    std::ifstream file(filePath);
    if (!file.is_open()) {
        m_impl->SetDefaults();
        Save(filePath);
        return true;
    }
    try {
        file >> m_impl->config;
        return true;
    }
    catch (...) {
        m_impl->SetDefaults();
        return false;
    }
}

bool ConfigManager::Save(const std::string& filePath) {
    std::ofstream file(filePath);
    if (!file.is_open()) return false;
    file << m_impl->config.dump(4);
    return true;
}

bool ConfigManager::Validate() {
    // Basic validation - ensure required keys exist
    auto& cfg = m_impl->config;
    return cfg.contains("vm") && cfg.contains("render") && cfg.contains("input");
}

bool ConfigManager::HasKey(const std::string& key) const {
    return m_impl->config.contains(key);
}

void ConfigManager::SetDefaults() {
    m_impl->SetDefaults();
}

VmConfig ConfigManager::GetVmConfig() const {
    VmConfig vm;
    auto& j = m_impl->config["vm"];
    vm.cpuCount = j.value("cpu_count", 4);
    vm.ramMB = j.value("ram_mb", 4096);
    vm.kernelPath = j.value("kernel_path", "");
    vm.ramdiskPath = j.value("ramdisk_path", "");
    vm.systemImagePath = j.value("system_image_path", "");
    vm.enableNetwork = j.value("enable_network", true);
    vm.enableAudio = j.value("enable_audio", true);
    vm.enableGpu = j.value("enable_gpu", true);
    vm.enableInput = j.value("enable_input", true);
    return vm;
}

RenderConfig ConfigManager::GetRenderConfig() const {
    RenderConfig rc;
    auto& j = m_impl->config["render"];
    std::string api = j.value("api", "vulkan");
    rc.api = (api == "dx12") ? GraphicsApi::DX12 : GraphicsApi::VULKAN;
    rc.targetFps = j.value("target_fps", 60);
    rc.vsync = j.value("vsync", true);
    rc.lowLatency = j.value("low_latency", true);
    rc.width = j.value("width", 1280);
    rc.height = j.value("height", 720);
    std::string wm = j.value("window_mode", "borderless");
    if (wm == "fullscreen") rc.windowMode = WindowMode::FULLSCREEN;
    else if (wm == "windowed") rc.windowMode = WindowMode::WINDOWED;
    else rc.windowMode = WindowMode::BORDERLESS;
    return rc;
}

InputConfig ConfigManager::GetInputConfig() const {
    InputConfig ic;
    auto& j = m_impl->config["input"];
    std::string pr = j.value("polling_rate", "1000hz");
    if (pr == "125hz") ic.pollingRate = PollingRate::_125HZ;
    else if (pr == "500hz") ic.pollingRate = PollingRate::_500HZ;
    else if (pr == "2000hz") ic.pollingRate = PollingRate::_2000HZ;
    else if (pr == "4000hz") ic.pollingRate = PollingRate::_4000HZ;
    else if (pr == "8000hz") ic.pollingRate = PollingRate::_8000HZ;
    else ic.pollingRate = PollingRate::_1000HZ;
    ic.sensitivity = j.value("sensitivity", 50.0);
    ic.smoothing = j.value("smoothing", false);
    ic.acceleration = j.value("acceleration", false);
    std::string aj = j.value("anti_jitter", "medium");
    if (aj == "off") ic.antiJitter = AntiJitterLevel::OFF;
    else if (aj == "low") ic.antiJitter = AntiJitterLevel::LOW;
    else if (aj == "high") ic.antiJitter = AntiJitterLevel::HIGH;
    else if (aj == "max") ic.antiJitter = AntiJitterLevel::MAX;
    else ic.antiJitter = AntiJitterLevel::MEDIUM;
    ic.rawInputSink = j.value("raw_input_sink", true);
    return ic;
}

void ConfigManager::SetVmConfig(const VmConfig& config) {
    auto& j = m_impl->config["vm"];
    j["cpu_count"] = config.cpuCount;
    j["ram_mb"] = config.ramMB;
    j["kernel_path"] = config.kernelPath;
    j["ramdisk_path"] = config.ramdiskPath;
    j["system_image_path"] = config.systemImagePath;
    j["enable_network"] = config.enableNetwork;
    j["enable_audio"] = config.enableAudio;
    j["enable_gpu"] = config.enableGpu;
    j["enable_input"] = config.enableInput;
}

void ConfigManager::SetRenderConfig(const RenderConfig& config) {
    auto& j = m_impl->config["render"];
    j["api"] = (config.api == GraphicsApi::DX12) ? "dx12" : "vulkan";
    j["target_fps"] = config.targetFps;
    j["vsync"] = config.vsync;
    j["low_latency"] = config.lowLatency;
    j["width"] = config.width;
    j["height"] = config.height;
}

void ConfigManager::SetInputConfig(const InputConfig& config) {
    auto& j = m_impl->config["input"];
    switch (config.pollingRate) {
        case PollingRate::_125HZ: j["polling_rate"] = "125hz"; break;
        case PollingRate::_500HZ: j["polling_rate"] = "500hz"; break;
        case PollingRate::_2000HZ: j["polling_rate"] = "2000hz"; break;
        case PollingRate::_4000HZ: j["polling_rate"] = "4000hz"; break;
        case PollingRate::_8000HZ: j["polling_rate"] = "8000hz"; break;
        default: j["polling_rate"] = "1000hz";
    }
    j["sensitivity"] = config.sensitivity;
    j["smoothing"] = config.smoothing;
    j["acceleration"] = config.acceleration;
}

} // namespace appex
