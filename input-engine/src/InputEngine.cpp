#include "input-engine/InputEngine.hpp"

namespace appex {

InputEngine::InputEngine() = default;
InputEngine::~InputEngine() = default;

bool InputEngine::Initialize(const InputConfig&) { return true; }
void InputEngine::Shutdown() {}
void InputEngine::StartCapture() {}
void InputEngine::StopCapture() {}

} // namespace appex
