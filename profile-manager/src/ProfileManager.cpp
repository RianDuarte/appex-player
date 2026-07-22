#include "profile-manager/ProfileManager.hpp"
#include <fstream>
#include <nlohmann/json.hpp>

namespace appex {

ProfileManager::ProfileManager() {
    m_profiles["default"] = {
        {"cpu_count", 4},
        {"ram_mb", 4096},
        {"enable_network", true},
        {"enable_gpu", true},
        {"enable_input", true}
    };
}

ProfileManager::~ProfileManager() = default;

bool ProfileManager::Initialize() {
    m_initialized = true;
    return LoadFromFile("profiles.json");
}

void ProfileManager::Shutdown() {
    SaveToFile("profiles.json");
    m_initialized = false;
}

bool ProfileManager::LoadFromFile(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) return false;
    try {
        auto j = nlohmann::json::parse(f);
        for (auto& [name, cfg] : j.items()) {
            m_profiles[name] = cfg.get<std::unordered_map<std::string, int>>();
        }
    } catch (...) { return false; }
    return true;
}

bool ProfileManager::SaveToFile(const std::string& path) {
    std::ofstream f(path);
    if (!f.is_open()) return false;
    nlohmann::json j = m_profiles;
    f << j.dump(4);
    return true;
}

bool ProfileManager::CreateProfile(const std::string& name) {
    if (m_profiles.count(name)) return false;
    m_profiles[name] = {};
    return true;
}

bool ProfileManager::DeleteProfile(const std::string& name) {
    return m_profiles.erase(name) > 0;
}

bool ProfileManager::SetValue(const std::string& profile, const std::string& key, int value) {
    m_profiles[profile][key] = value;
    return true;
}

int ProfileManager::GetValue(const std::string& profile, const std::string& key, int def) const {
    auto it = m_profiles.find(profile);
    if (it == m_profiles.end()) return def;
    auto vit = it->second.find(key);
    if (vit == it->second.end()) return def;
    return vit->second;
}

std::vector<std::string> ProfileManager::ListProfiles() const {
    std::vector<std::string> names;
    for (auto& [name, _] : m_profiles) names.push_back(name);
    return names;
}

} // namespace appex
