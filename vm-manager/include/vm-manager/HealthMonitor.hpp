#pragma once
#include "engine-core/Types.hpp"
#include <functional>
#include <atomic>
#include <chrono>
#include <thread>
#include <memory>

namespace appex {

class VmManager;

struct HealthStatus {
    bool vmRunning = false;
    bool agentConnected = false;
    uint64_t uptimeMs = 0;
    double hostCpuUsage = 0.0;
    uint64_t totalVmExits = 0;
    uint64_t lastVmExitCount = 0;
    uint32_t heartbeatsMissed = 0;
    bool crashed = false;
    std::string crashReason;
};

class HealthMonitor {
public:
    explicit HealthMonitor(VmManager* vmManager);
    ~HealthMonitor();

    void Start(uint32_t intervalMs = 500);
    void Stop();

    bool IsRunning() const;
    HealthStatus GetStatus() const;

    void NotifyHeartbeat();
    void RecordVmExit();

    using CrashCallback = std::function<void(const std::string& reason)>;
    void SetCrashCallback(CrashCallback cb);

private:
    VmManager* m_vmManager;
    std::atomic<bool> m_running{ false };
    std::thread m_monitorThread;
    uint32_t m_intervalMs = 500;

    // State
    mutable std::mutex m_mutex;
    HealthStatus m_status;
    uint32_t m_heartbeatCounter = 0;
    std::chrono::steady_clock::time_point m_startTime;
    std::chrono::steady_clock::time_point m_lastHeartbeat;
    CrashCallback m_crashCallback;

    void MonitorLoop();
};

} // namespace appex
