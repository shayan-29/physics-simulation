#ifndef UTILS_IMAGE_HPP
#define UTILS_IMAGE_HPP

#include <vulkan/vulkan_core.h>
#include <vector>

#include "device.hpp"

namespace vps {
VkFormat findSupportedFormat(const Device& device,
                             const std::vector<VkFormat>& candidates,
                             VkImageTiling tiling,
                             VkFormatFeatureFlags features);

void transitionImageLayout(const VkCommandBuffer& cmdBuffer,
                           VkImage image,
                           VkFormat format,
                           VkImageLayout oldLayout,
                           VkImageLayout newLayout,
                           uint32_t mipLevels);

bool hasStencilComponent(VkFormat format);

VkFormat findDepthFormat(const Device& device);

void generateMipmaps(const Device& device,
                     const VkCommandBuffer& cmdBuffer,
                     VkImage image,
                     VkFormat imageFormat,
                     int32_t width,
                     int32_t height,
                     uint32_t mipLevels);
}  // namespace vps

#endif
