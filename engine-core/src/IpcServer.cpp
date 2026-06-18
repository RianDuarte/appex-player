#include "engine-core/IpcServer.hpp"
#include <Windows.h>
#include <thread>
#include <atomic>

namespace appex {

class IpcServer::Impl {
public:
    HANDLE pipeHandle = INVALID_HANDLE_VALUE;
    std::atomic<bool> running{ false };
    std::thread workerThread;
    IpcCommandHandler commandHandler;
    std::string pipeName;

    void WorkerLoop() {
        while (running) {
            pipeHandle = CreateNamedPipeA(
                pipeName.c_str(),
                PIPE_ACCESS_DUPLEX,
                PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
                PIPE_UNLIMITED_INSTANCES,
                4096, 4096, 0, nullptr);

            if (pipeHandle == INVALID_HANDLE_VALUE) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }

            bool connected = ConnectNamedPipe(pipeHandle, nullptr)
                ? true : (GetLastError() == ERROR_PIPE_CONNECTED);

            if (!connected) {
                CloseHandle(pipeHandle);
                continue;
            }

            // Read commands
            char buffer[4096];
            DWORD bytesRead;

            while (running && ReadFile(pipeHandle, buffer, sizeof(buffer) - 1, &bytesRead, nullptr)) {
                buffer[bytesRead] = '\0';
                std::string request(buffer);

                // Simple command parsing
                std::string response;
                if (commandHandler) {
                    response = commandHandler(request, "");
                } else {
                    response = "{\"error\": \"no handler\"}";
                }

                DWORD bytesWritten;
                WriteFile(pipeHandle, response.c_str(),
                          static_cast<DWORD>(response.size()), &bytesWritten, nullptr);
            }

            CloseHandle(pipeHandle);
            pipeHandle = INVALID_HANDLE_VALUE;
        }
    }
};

IpcServer::IpcServer() : m_impl(std::make_unique<Impl>()) {}
IpcServer::~IpcServer() { Stop(); }

bool IpcServer::Start(const std::string& pipeName) {
    if (m_impl->running) return true;

    m_impl->pipeName = pipeName;
    m_impl->running = true;
    m_impl->workerThread = std::thread(&Impl::WorkerLoop, m_impl.get());

    return true;
}

void IpcServer::Stop() {
    m_impl->running = false;
    if (m_impl->pipeHandle != INVALID_HANDLE_VALUE) {
        CancelIoEx(m_impl->pipeHandle, nullptr);
        CloseHandle(m_impl->pipeHandle);
        m_impl->pipeHandle = INVALID_HANDLE_VALUE;
    }
    if (m_impl->workerThread.joinable()) {
        m_impl->workerThread.join();
    }
}

bool IpcServer::IsRunning() const {
    return m_impl->running;
}

void IpcServer::SetCommandHandler(IpcCommandHandler handler) {
    m_impl->commandHandler = std::move(handler);
}

} // namespace appex
