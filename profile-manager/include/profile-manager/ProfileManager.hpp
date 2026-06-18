#pragma once
#include "engine-core/Types.hpp"
#include <string>
#include <vector>

namespace appex {

class ProfileManager {
public:
    ProfileManager();
    ~ProfileManager();

    bool Initialize();
    void Shutdown();
};

} // namespace appex
