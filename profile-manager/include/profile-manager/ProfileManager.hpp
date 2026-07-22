#pragma once
#include "engine-core/Types.hpp"
#include "engine-core/modules/IProfileManager.hpp"
#include <string>
#include <vector>
#include <unordered_map>

namespace appex {

class ProfileManager : public IProfileManager {
public:
    ProfileManager();
    ~ProfileManager() override;

    bool Initialize() override;
    void Shutdown() override;

    bool CreateProfile(const std::string& name) override;
    bool DeleteProfile(const std::string& name) override;
    bool SetValue(const std::string& profile, const std::string& key, int value) override;
    int GetValue(const std::string& profile, const std::string& key, int def = 0) const override;
    std::vector<std::string> ListProfiles() const override;

private:
    bool LoadFromFile(const std::string& path);
    bool SaveToFile(const std::string& path);

    std::unordered_map<std::string, std::unordered_map<std::string, int>> m_profiles;
    bool m_initialized = false;
};

} // namespace appex
