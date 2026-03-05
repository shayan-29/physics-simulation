#ifndef GRAPHICS_IMAGE_ATTACHMENT_HPP
#define GRAPHICS_IMAGE_ATTACHMENT_HPP

#include <vulkan/vulkan_core.h>
#include <vector>
#include "device.hpp"
#include "graphics/swap-chain.hpp"

class ImageAttachment {
 public:
  VkImage image;
  VmaAllocation imageAllocation;
  VkImageView imageView;

  ImageAttachment(const Device& device,
                  const SwapChain& swapChain,
                  VkFormat format,
                  VkImageUsageFlags usage,
                  VkImageAspectFlags aspectFlags,
                  uint32_t mipLevels = 1,
                  VkImageTiling tiling = VK_IMAGE_TILING_OPTIMAL);
  ~ImageAttachment();

  void destroy();

 private:
  const Device& device;
  const SwapChain& swapChain;
};

#endif
