#include "profile-manager/ProfileManager.hpp"

namespace appex {

ProfileManager::ProfileManager() = default;
ProfileManager::~ProfileManager() = default;

bool ProfileManager::Initialize() { return true; }
void ProfileManager::Shutdown() {}

} // namespace appex
