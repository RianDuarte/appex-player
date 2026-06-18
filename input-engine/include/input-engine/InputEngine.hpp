#pragma once
#include "engine-core/Types.hpp"

namespace appex {

class InputEngine {
public:
    InputEngine();
    ~InputEngine();

    bool Initialize(const InputConfig& config);
    void Shutdown();
    void StartCapture();
    void StopCapture();
};

} // namespace appex
