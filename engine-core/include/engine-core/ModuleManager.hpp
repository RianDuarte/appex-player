#pragma once
#include "Types.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace appex {

// Forward declarations for module interfaces
class IVmManager;
class IRenderBridge;
class IInputEngine;
class IProfileManager;
class ITelemetry;

class ModuleManager {
public:
    ModuleManager();
    ~ModuleManager();

    bool LoadModules();
    void UnloadModules();
    bool ReloadModule(const std::string& moduleName);
    bool RegisterModule(const std::string& name, void* instance);
    void UnregisterModule(const std::string& name);

    template<typename T>
    T* GetModule(const std::string& name) const;

    IVmManager* GetVmManager() const;
    IRenderBridge* GetRenderBridge() const;
    IInputEngine* GetInputEngine() const;
    IProfileManager* GetProfileManager() const;
    ITelemetry* GetTelemetry() const;

    std::vector<std::string> GetLoadedModules() const;

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace appex
