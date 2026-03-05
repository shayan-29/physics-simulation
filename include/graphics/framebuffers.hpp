#pragma once
#ifndef GRAPHICS_FRAMEBUFFERS_H
#define GRAPHICS_FRAMEBUFFERS_H

#include <vulkan/vulkan_core.h>
#include <vector>

#include "device.hpp"
#include "graphics/swap-chain.hpp"

class Framebuffers {
 public:
  std::vector<VkFramebuffer> swapChainFramebuffers;

  Framebuffers(const Device& device,
               const SwapChain& swapChain,
               const VkRenderPass& renderPass,
               const std::vector<VkImageView>& attachments);
  ~Framebuffers();

  void destroy();

 protected:
  const Device& device;
};

#endif
