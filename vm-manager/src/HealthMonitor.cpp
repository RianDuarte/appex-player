#include "vm-manager/HealthMonitor.hpp"
#include "vm-manager/VmManager.hpp"
#include "engine-core/Logger.hpp"

namespace appex {

HealthMonitor::HealthMonitor(VmManager* vmManager)
    : m_vmManager(vmManager)
{
}

HealthMonitor::~HealthMonitor() {
    Stop();
}

void HealthMonitor::Start(uint32_t intervalMs) {
    if (m_running.exchange(true)) return;

    m_intervalMs = intervalMs;
    m_startTime = std::chrono::steady_clock::now();
    m_lastHeartbeat = m_startTime;
    m_status = {};
    m_heartbeatCounter = 0;

    m_monitorThread = std::thread(&HealthMonitor::MonitorLoop, this);

    LOG_INFO("Health monitor started (interval={}ms)", intervalMs);
}

void HealthMonitor::Stop() {
    if (!m_running.exchange(false)) return;

    if (m_monitorThread.joinable()) {
        m_monitorThread.join();
    }

    LOG_INFO("Health monitor stopped");
}

bool HealthMonitor::IsRunning() const {
    return m_running;
}

HealthStatus HealthMonitor::GetStatus() const {
    std::lock_guard<std::mutex> lock(m_mutex);

    HealthStatus status = m_status;
    auto now = std::chrono::steady_clock::now();
    status.uptimeMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - m_startTime).count();

    return status;
}

void HealthMonitor::NotifyHeartbeat() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_lastHeartbeat = std::chrono::steady_clock::now();
    m_heartbeatCounter++;
    m_status.heartbeatsMissed = 0;
}

void HealthMonitor::RecordVmExit() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_status.totalVmExits++;
}

void HealthMonitor::SetCrashCallback(CrashCallback cb) {
    m_crashCallback = std::move(cb);
}

void HealthMonitor::MonitorLoop() {
    while (m_running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(m_intervalMs));

        if (!m_running) break;

        {
            std::lock_guard<std::mutex> lock(m_mutex);

            auto now = std::chrono::steady_clock::now();

            // Check for heartbeat timeout (crashed)
            auto sinceHeartbeat = std::chrono::duration_cast<std::chrono::milliseconds>(
                now - m_lastHeartbeat).count();

            if (sinceHeartbeat > 5000) { // 5 second timeout
                m_status.heartbeatsMissed++;
                m_status.crashed = true;

                if (m_status.heartbeatsMissed >= 3) {
                    m_status.crashReason = "Heartbeat timeout (VM not responding)";

                    LOG_ERROR("HealthMonitor: VM crash detected - {}", m_status.crashReason);

                    if (m_crashCallback) {
                        m_crashCallback(m_status.crashReason);
                    }

                    m_running = false;
                    break;
                }
            } else {
                m_status.heartbeatsMissed = 0;
                m_status.crashed = false;
            }

            // Update VM running status
            if (m_vmManager) {
                m_status.vmRunning = (m_vmManager->GetState() == VmState::RUNNING);
            }
        }
    }
}

} // namespace appex
