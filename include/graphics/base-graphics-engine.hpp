#ifndef GRAPHICS_BASE_GRAPHICS_ENGINE_HPP
#define GRAPHICS_BASE_GRAPHICS_ENGINE_HPP

#include <vulkan/vulkan_core.h>
#include <memory>
#include <vector>

#include "command-pool.hpp"
#include "device.hpp"
#include "model.hpp"
#include "swap-chain.hpp"

namespace vpsBaseGraphicsEngine {
extern void create(const Device& device,
                   const SwapChain& swapChain,
                   const CommandPool& commandPool,
                   const std::vector<std::unique_ptr<Model>>& models,
                   uint32_t numOfFrames);
extern void destroy();

/** @brief writes the graphics commands we want to execute into a command buffer.  */
extern const VkCommandBuffer recordCommandBuffer(uint32_t currentFrame,
                                                 uint32_t swapChainImageIndex);

extern void onSwapChainReset(const SwapChain& swapChain);
}  // namespace vpsBaseGraphicsEngine

#endif
