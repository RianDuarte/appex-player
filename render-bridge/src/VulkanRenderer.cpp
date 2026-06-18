#include "render-bridge/VulkanRenderer.hpp"

namespace appex {

VulkanRenderer::VulkanRenderer() = default;
VulkanRenderer::~VulkanRenderer() = default;

bool VulkanRenderer::Initialize() { return true; }
void VulkanRenderer::Shutdown() {}

} // namespace appex
