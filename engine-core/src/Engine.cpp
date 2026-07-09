#include "engine-core/Engine.hpp"
#include "engine-core/EventBus.hpp"
#include "engine-core/ModuleManager.hpp"
#include "engine-core/ConfigManager.hpp"
#include "engine-core/Logger.hpp"
#include "engine-core/IpcServer.hpp"
#include "AppexHyperClient.hpp"

namespace appex {

class Engine::Impl {
public:
    std::unique_ptr<EventBus> eventBus;
    std::unique_ptr<ModuleManager> moduleManager;
    std::unique_ptr<ConfigManager> configManager;
    std::unique_ptr<IpcServer> ipcServer;
    std::atomic<bool> running{ false };

    void SetupIpcHandler() {
        ipcServer->SetCommandHandler([this](const std::string& cmd, const std::string&) -> std::string {
            if (cmd.find("start_vm") != std::string::npos) {
                // TODO: Delegate to VmManager
                return "{\"status\": \"ok\", \"message\": \"VM starting\"}";
            }
            if (cmd.find("stop_vm") != std::string::npos) {
                // TODO
                return "{\"status\": \"ok\", \"message\": \"VM stopping\"}";
            }
            if (cmd.find("get_telemetry") != std::string::npos) {
                return "{\"status\": \"ok\", \"data\": {}}";
            }
            return "{\"error\": \"unknown command\"}";
        });
    }
};

Engine::Engine() : m_impl(std::make_unique<Impl>()) {}
Engine::~Engine() { Shutdown(); }

bool Engine::Initialize() {
    Logger::Instance().Init("appex.log", LogLevel::INFO);
    LOG_INFO("APPEXPlayer Engine v{} initializing", "0.1.0");

    m_impl->eventBus = std::make_unique<EventBus>();
    m_impl->moduleManager = std::make_unique<ModuleManager>();
    m_impl->configManager = std::make_unique<ConfigManager>();
    m_impl->ipcServer = std::make_unique<IpcServer>();

    if (!m_impl->configManager->Load()) {
        LOG_WARN("Using default configuration");
    }

    if (!m_impl->moduleManager->LoadModules()) {
        LOG_ERROR("Failed to load modules");
        return false;
    }

    m_impl->SetupIpcHandler();
    if (!m_impl->ipcServer->Start()) {
        LOG_ERROR("Failed to start IPC server");
        return false;
    }

    LOG_INFO("Engine initialized successfully");
    return true;
}

void Engine::Shutdown() {
    // Use a dedicated shutdown guard to prevent multiple calls
    static std::atomic<bool> shuttingDown{ false };
    if (shuttingDown.exchange(true)) return;

    m_impl->running = false;

    LOG_INFO("Engine shutting down");

    if (m_impl->ipcServer) m_impl->ipcServer->Stop();
    if (m_impl->moduleManager) m_impl->moduleManager->UnloadModules();
    if (m_impl->eventBus) {
        m_impl->eventBus->Publish({ SystemEvent::ENGINE_SHUTDOWN,
            std::chrono::system_clock::now(), {} });
    }

    Logger::Instance().Shutdown();
}

int Engine::Run() {
    if (!Initialize()) {
        LOG_CRITICAL("Engine initialization failed");
        return 1;
    }

    // Query APPEXHyper driver status
    {
        AppexHyperClient client;
        DriverStatusSnapshot status = client.GetFullStatusSnapshot();

        printf("\n=== APPEXHyper Driver Status ===\n");
        if (status.DriverAvailable) {
            printf("  Status:        ONLINE\n");
            printf("  Driver:        %s\n", status.DriverName.c_str());
            printf("  Phase:         %s\n", status.PhaseName.c_str());
            printf("  Build:         %s\n", status.BuildId.c_str());
            printf("  Version:       %u.%u.%u\n", status.VersionMajor, status.VersionMinor, status.VersionPatch);
            printf("  ABI:           %s\n", status.AbiOk ? "OK" : "MISMATCH");
            printf("  Runtime:       %s\n", status.RuntimeAllowed ? "ALLOWED" : "LOCKED");
            printf("  HardBlock:     %s\n", status.FinalHardBlock ? "ACTIVE" : "INACTIVE");
            printf("  VMX:           %s\n", status.VmxEnabled ? "ENABLED" : "DISABLED");
            printf("  VMCS:          %s\n", status.VmcsAllocated ? "ALLOCATED" : "NOT ALLOCATED");
            printf("  HyperPlatform: %s\n", status.HyperPlatformLinked ? "LINKED" : "NOT LINKED");
            printf("  Android Boot:  %s\n", status.AndroidBootAllowed ? "ALLOWED" : "BLOCKED");
            printf("  Ping Counter:  %llu\n", (unsigned long long)status.PingCounter);
            printf("  VMX Caps:      %s\n", status.VmxCapabilityQueried ? "QUERIED" : "N/A");
            if (status.VmxCapabilityQueried) {
                printf("    CPUID VMX:     %s\n", status.CpuidVmxSupported ? "YES" : "NO");
                printf("    CPUID HyperV:  %s\n", status.CpuidHypervisorPresent ? "YES" : "NO");
                printf("    FEAT_CTRL:     %s\n", status.FeatureControlLocked ? "LOCKED" : "UNLOCKED");
                printf("    VMX Outside:   %s\n", status.FeatureControlVmxOutsideSmx ? "YES" : "NO");
                printf("    VMX_BASIC:     %s\n", status.VmxBasicReadable ? "READABLE" : "N/A");
                printf("    Revision:      0x%x\n", status.VmxRevisionId);
                printf("    Region Size:   %u\n", status.VmxRegionSize);
                printf("    True Ctrls:    %s\n", status.VmxTrueControlsSupported ? "YES" : "NO");
                printf("    Next Phase:    %s\n", status.VmxAllowedForNextPhase ? "ALLOWED" : "BLOCKED");
            }
        } else {
            printf("  Status:        OFFLINE\n");
            printf("  Error:         [%u] %s\n", status.LastErrorCode, status.LastErrorMessage.c_str());
        }
        printf("  Timestamp:     %s\n", status.Timestamp.c_str());
        printf("=================================\n\n");
    }

    m_impl->running = true;
    LOG_INFO("Engine is running. Waiting for commands...");

    // Main loop - keep alive
    while (m_impl->running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    Shutdown();
    return 0;
}

bool Engine::IsRunning() const { return m_impl->running; }

EventBus* Engine::GetEventBus() const { return m_impl->eventBus.get(); }
ModuleManager* Engine::GetModuleManager() const { return m_impl->moduleManager.get(); }
ConfigManager* Engine::GetConfigManager() const { return m_impl->configManager.get(); }
IpcServer* Engine::GetIpcServer() const { return m_impl->ipcServer.get(); }

} // namespace appex
