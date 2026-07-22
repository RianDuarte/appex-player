#include "engine-core/ModuleManager.hpp"
#include <unordered_map>
#include <memory>

namespace appex {

class ModuleManager::Impl {
public:
    std::unordered_map<std::string, void*> modules;
    bool loaded = false;
};

ModuleManager::ModuleManager() : m_impl(std::make_unique<Impl>()) {}
ModuleManager::~ModuleManager() { UnloadModules(); }

bool ModuleManager::LoadModules() {
    if (m_impl->loaded) return true;
    m_impl->loaded = true;
    return true;
}

void ModuleManager::UnloadModules() {
    m_impl->modules.clear();
    m_impl->loaded = false;
}

bool ModuleManager::ReloadModule(const std::string& moduleName) {
    // Dynamic loading not yet implemented - modules are linked statically
    return false;
}

bool ModuleManager::RegisterModule(const std::string& name, void* instance) {
    m_impl->modules[name] = instance;
    return true;
}

void ModuleManager::UnregisterModule(const std::string& name) {
    m_impl->modules.erase(name);
}

IVmManager* ModuleManager::GetVmManager() const {
    auto it = m_impl->modules.find("vm-manager");
    return it != m_impl->modules.end() ? static_cast<IVmManager*>(it->second) : nullptr;
}

IRenderBridge* ModuleManager::GetRenderBridge() const {
    auto it = m_impl->modules.find("render-bridge");
    return it != m_impl->modules.end() ? static_cast<IRenderBridge*>(it->second) : nullptr;
}

IInputEngine* ModuleManager::GetInputEngine() const {
    auto it = m_impl->modules.find("input-engine");
    return it != m_impl->modules.end() ? static_cast<IInputEngine*>(it->second) : nullptr;
}

IProfileManager* ModuleManager::GetProfileManager() const {
    auto it = m_impl->modules.find("profile-manager");
    return it != m_impl->modules.end() ? static_cast<IProfileManager*>(it->second) : nullptr;
}

ITelemetry* ModuleManager::GetTelemetry() const {
    auto it = m_impl->modules.find("telemetry");
    return it != m_impl->modules.end() ? static_cast<ITelemetry*>(it->second) : nullptr;
}

std::vector<std::string> ModuleManager::GetLoadedModules() const {
    std::vector<std::string> names;
    for (const auto& [name, _] : m_impl->modules) {
        names.push_back(name);
    }
    return names;
}

} // namespace appex
