#pragma once
#include <string>
#include <vector>

namespace appex {

class IProfileManager {
public:
    virtual ~IProfileManager() = default;
    virtual bool Initialize() = 0;
    virtual void Shutdown() = 0;
    virtual bool CreateProfile(const std::string& name) = 0;
    virtual bool DeleteProfile(const std::string& name) = 0;
    virtual bool SetValue(const std::string& profile, const std::string& key, int value) = 0;
    virtual int GetValue(const std::string& profile, const std::string& key, int def = 0) const = 0;
    virtual std::vector<std::string> ListProfiles() const = 0;
};

} // namespace appex
