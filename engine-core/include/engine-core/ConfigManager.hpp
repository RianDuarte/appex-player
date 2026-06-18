#pragma once
#include "Types.hpp"
#include <string>
#include <unordered_map>
#include <memory>

namespace appex {

class ConfigManager {
public:
    ConfigManager();
    ~ConfigManager();

    bool Load(const std::string& filePath = "config.json");
    bool Save(const std::string& filePath = "config.json");
    bool Validate();

    template<typename T>
    T Get(const std::string& key, T defaultValue = T()) const;

    template<typename T>
    void Set(const std::string& key, T value);

    bool HasKey(const std::string& key) const;
    void SetDefaults();

    VmConfig GetVmConfig() const;
    RenderConfig GetRenderConfig() const;
    InputConfig GetInputConfig() const;

    void SetVmConfig(const VmConfig& config);
    void SetRenderConfig(const RenderConfig& config);
    void SetInputConfig(const InputConfig& config);

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace appex
