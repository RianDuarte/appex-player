#pragma once
#include <Windows.h>

namespace appex {

class RawInputHandler {
public:
    RawInputHandler();
    ~RawInputHandler();

    bool Initialize(HWND windowHandle);
    void Shutdown();
};

} // namespace appex
