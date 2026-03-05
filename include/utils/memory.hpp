#ifndef UTILS_MEMORY_HPP
#define UTILS_MEMORY_HPP

#include <vulkan/vulkan_core.h>
#include <optional>
#include <vector>

#include "VmaUsage.hpp"
#include "command-pool.hpp"
#include "device.hpp"
#include "helpers/one-time-command-buffer.hpp"
#include "utils/exception.hpp"

namespace vps {
/**
 * @brief Helper function to create a buffer object (e.g., a vertex buffer, index buffer, etc; not
 * command buffers)
 *
 * @param size The size of the buffer
 * @param usage Flags indicating the buffer's usage
 * @param buffer Output variable to write the buffer handle to
 * @param allocation Output variable to the buffer's memory allocation handle to
 * @param vmaFlags (optional) The flags for when creating the VMA allocation. Default value:
 * `std::nullopt`
 */
void createBuffer(const VmaAllocator& allocator,
                  VkDeviceSize size,
                  const VkBufferUsageFlags& usage,
                  VkBuffer& buffer,
                  VmaAllocation& allocation,
                  std::optional<VmaAllocationCreateFlags> vmaFlags = std::nullopt);

/**
 * @brief Create a Image object
 *
 * @param allocator
 * @param width
 * @param height
 * @param mipLevels
 * @param msaaSamples
 * @param format
 * @param tiling The tiling field can have one of two values:
 *
 * - VK_IMAGE_TILING_LINEAR: Pixels are laid out in row-major order

 * - VK_IMAGE_TILING_OPTIMAL: Pixels are laid out in an implementation defined order for
 * optimal access
 *
 * Unlike the layout of an image, the tiling mode cannot be changed at a later time.
 * If you want to be able to directly access texels in the memory of the image, then you must use
 * VK_IMAGE_TILING_LINEAR. However, if you're using a staging buffer instead of staging image to
 * copy image data, this won’t be necessary. Instead, you can use VK_IMAGE_TILING_OPTIMAL for
 * efficient access from the shader.
 * @param usage
 * @param image
 * @param allocation
 */
void createImage(const VmaAllocator& allocator,
                 uint32_t width,
                 uint32_t height,
                 uint32_t mipLevels,
                 const VkSampleCountFlagBits& msaaSamples,
                 const VkFormat& format,
                 const VkImageTiling& tiling,
                 const VkImageUsageFlags& usage,
                 VkImage& image,
                 VmaAllocation& allocation);

VkImageView createImageView(const VkDevice& device,
                            const VkImage& image,
                            VkFormat format,
                            VkImageAspectFlags aspectFlags,
                            uint32_t mipLevels);

/** @brief creates a basic image view for every given image */
void createImageViews(const VkDevice& device,
                      const std::vector<VkImage>& images,
                      VkFormat format,
                      VkImageAspectFlags aspectFlags,
                      uint32_t mipLevels,
                      std::vector<VkImageView>& imageViews);

/**
 * @brief Uses the given `cmdBuffer` to copy `size` number of data points from `srcBuffer` at the
 * `srcOffset` to `dstBuffer` at the `dstOffset`
 *
 * @param srcBuffer
 * @param dstBuffer
 * @param size
 * @param srcOffset Optional
 * @param dstOffset Optional
 */
void copyBuffer(const VkCommandBuffer& cmdBuffer,
                VkBuffer srcBuffer,
                VkBuffer dstBuffer,
                VkDeviceSize size,
                VkDeviceSize srcOffset = 0,
                VkDeviceSize dstOffset = 0);

void copyBufferToImage(const VkCommandBuffer& cmdBuffer,
                       VkBuffer buffer,
                       VkImage image,
                       uint32_t width,
                       uint32_t height,
                       VkDeviceSize bufferOffset = 0,
                       VkOffset3D imageOffset = {0, 0, 0});

VkShaderModule createShaderModule(const Device& device, const std::vector<char>& code);

template <typename T>
void updateUniformBufferObject(const Device& device,
                               const CommandPool& commandPool,
                               T& ubo,
                               VkDeviceSize offset,
                               VmaAllocation& allocation,
                               VkBuffer& buffer) {
  VkDeviceSize uboSize = sizeof(ubo);

  // See
  // https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/usage_patterns.html#usage_patterns_advanced_data_uploading
  // for the different ways in which we can allocate the UBO to the GPU buffer.
  // Fetching the memory property flags that was used for creating the GPU allocation
  VkMemoryPropertyFlags memPropFlags;
  vmaGetAllocationMemoryProperties(device.allocator, allocation, &memPropFlags);

  // Fetching the allocation info used for creating the GPU allocation
  VmaAllocationInfo allocInfo;
  vmaGetAllocationInfo(device.allocator, allocation, &allocInfo);

  if (memPropFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) {
    // Allocation ended up in a mappable memory and is already mapped - write to it directly.
    memcpy((char*)(allocInfo.pMappedData) + offset, &ubo, uboSize);
    if (vmaFlushAllocation(device.allocator, allocation, offset, uboSize) != VK_SUCCESS)
      throw_exception("Unable to allocate UBO in buffer");
  } else {
    // Allocation ended up in a non-mappable memory - a transfer using a staging buffer is required.
    // Creating the staging buffer
    VkBuffer stagingBuffer;
    VmaAllocation stagingAllocation;
    vps::createBuffer(
        device.allocator, uboSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, stagingBuffer,
        stagingAllocation,
        VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT);

    // Fetching the allocation info used for creating the staging allocation
    VmaAllocationInfo stagingAllocInfo;
    vmaGetAllocationInfo(device.allocator, allocation, &stagingAllocInfo);

    // Copying over the ubo data to the staging buffer
    memcpy(stagingAllocInfo.pMappedData, &ubo, uboSize);
    if (vmaFlushAllocation(device.allocator, stagingAllocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
      throw_exception("Unable to stage UBO");

    // Copying the staging buffer to the main GPU buffer at the right offset
    OneTimeCommandBuffer(device, commandPool, [=](VkCommandBuffer& commandBuffer) {
      vps::copyBuffer(commandBuffer, stagingBuffer, buffer, uboSize, 0, offset);
    });
  }
}

}  // namespace vps
#endif
