#pragma once
#include "Types.hpp"
#include <memory>
#include <string>

namespace appex {

class EventBus;
class ModuleManager;
class ConfigManager;
class Logger;
class IpcServer;

class Engine {
public:
    Engine();
    ~Engine();

    bool Initialize();
    void Shutdown();
    int Run();

    bool IsRunning() const;

    EventBus* GetEventBus() const;
    ModuleManager* GetModuleManager() const;
    ConfigManager* GetConfigManager() const;
    IpcServer* GetIpcServer() const;

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace appex
