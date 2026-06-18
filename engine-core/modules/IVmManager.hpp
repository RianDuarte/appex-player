#pragma once
#include "engine-core/Types.hpp"
#include <string>
#include <vector>
#include <functional>

namespace appex {

class IVmManager {
public:
    virtual ~IVmManager() = default;

    virtual bool Initialize(const VmConfig& config) = 0;
    virtual void Shutdown() = 0;

    virtual bool CreateVm() = 0;
    virtual bool Boot() = 0;
    virtual bool ShutdownVm() = 0;
    virtual bool Reset() = 0;

    virtual VmState GetState() const = 0;
    virtual VmInfo GetInfo() const = 0;

    virtual bool SetCpuCount(uint32_t count) = 0;
    virtual bool SetRamSize(uint64_t mb) = 0;

    virtual bool CreateSnapshot(const std::string& name) = 0;
    virtual bool RestoreSnapshot(const std::string& name) = 0;
    virtual std::vector<std::string> ListSnapshots() = 0;

    using CrashCallback = std::function<void(int code)>;
    using StateChangeCallback = std::function<void(VmState, VmState)>;

    virtual void SetCrashCallback(CrashCallback cb) = 0;
    virtual void SetStateChangeCallback(StateChangeCallback cb) = 0;
};

} // namespace appex
