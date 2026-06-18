#include "input-engine/RawInputHandler.hpp"

namespace appex {

RawInputHandler::RawInputHandler() = default;
RawInputHandler::~RawInputHandler() = default;

bool RawInputHandler::Initialize(HWND) { return true; }
void RawInputHandler::Shutdown() {}

} // namespace appex
