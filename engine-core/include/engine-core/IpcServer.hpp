#pragma once
#include "Types.hpp"
#include <string>
#include <memory>
#include <functional>

namespace appex {

using IpcCommandHandler = std::function<std::string(const std::string& command, const std::string& params)>;

class IpcServer {
public:
    IpcServer();
    ~IpcServer();

    bool Start(const std::string& pipeName = "\\\\.\\pipe\\APPEXPlayer");
    void Stop();
    bool IsRunning() const;

    void SetCommandHandler(IpcCommandHandler handler);

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace appex
