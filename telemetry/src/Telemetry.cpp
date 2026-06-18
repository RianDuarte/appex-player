#include "telemetry/Telemetry.hpp"

namespace appex {

Telemetry::Telemetry() = default;
Telemetry::~Telemetry() = default;

bool Telemetry::Initialize() { return true; }
void Telemetry::Shutdown() {}

} // namespace appex
