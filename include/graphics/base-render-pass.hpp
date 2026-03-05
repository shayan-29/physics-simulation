#ifndef GRAPHICS_BASE_RENDER_PASS_HPP
#define GRAPHICS_BASE_RENDER_PASS_HPP

#include <vulkan/vulkan_core.h>

#include "device.hpp"
#include "graphics/swap-chain.hpp"

namespace vps {
extern void createBaseRenderPass(const Device& device, const SwapChain& swapChain);
extern void destroyBaseRenderPass();
extern const VkRenderPass getBaseRenderPass();
}  // namespace vps

#endif
