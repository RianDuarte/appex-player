#pragma once
#include "engine-core/Types.hpp"
#include <string>

namespace appex {

class Telemetry {
public:
    Telemetry();
    ~Telemetry();

    bool Initialize();
    void Shutdown();
};

} // namespace appex
