#include "utils/memory.hpp"

#include <sstream>

#include "utils/exception.hpp"

void vps::createBuffer(const VmaAllocator& allocator,
                       VkDeviceSize size,
                       const VkBufferUsageFlags& usage,
                       VkBuffer& buffer,
                       VmaAllocation& allocation,
                       std::optional<VmaAllocationCreateFlags> vmaFlags) {
  VkBufferCreateInfo bufferInfo{};
  bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  bufferInfo.size = size;  // specifies the size of the buffer in bytes.

  // The second field is usage, which indicates for which purposes the data in the buffer is going
  // to be used. It is possible to specify multiple purposes using a bitwise or. Our use case will
  // be a vertex buffer
  bufferInfo.usage = usage;

  // Just like the images in the swap chain, buffers can also be owned by a specific queue family or
  // be shared between multiple at the same time. The buffer will only be used from the graphics
  // queue, so we can stick to exclusive access.
  bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

  // Creating the memory allocation for this buffer
  VmaAllocationCreateInfo allocInfo = {};
  allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
  if (vmaFlags.has_value())
    allocInfo.flags = vmaFlags.value();

  if (vmaCreateBuffer(allocator, &bufferInfo, &allocInfo, &buffer, &allocation, nullptr) !=
      VK_SUCCESS) {
    std::ostringstream o;
    o << "Unable to create buffer with the following VkBuffer usage(s): " << usage;
    throw_exception(o.str());
  }
}

void vps::createImage(const VmaAllocator& allocator,
                      uint32_t width,
                      uint32_t height,
                      uint32_t mipLevels,
                      const VkSampleCountFlagBits& msaaSamples,
                      const VkFormat& format,
                      const VkImageTiling& tiling,
                      const VkImageUsageFlags& usage,
                      VkImage& image,
                      VmaAllocation& allocation) {
  // Creating an image object
  VkImageCreateInfo imageInfo{};
  imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;

  // It is possible to create 1D, 2D and 3D images. One dimensional images can be used to store an
  // array of data or gradient, two dimensional images are mainly used for general images, and three
  // dimensional images can be used to store voxel volumes, for example.
  imageInfo.imageType = VK_IMAGE_TYPE_2D;

  imageInfo.extent.width = (uint32_t)(width);
  imageInfo.extent.height = (uint32_t)(height);
  imageInfo.extent.depth = 1;  // setting depth to 1 since we're creating 2D images

  imageInfo.mipLevels = mipLevels;

  // Our images will not be an array
  imageInfo.arrayLayers = 1;

  imageInfo.format = format;

  imageInfo.tiling = tiling;

  // There are only two possible values for the initialLayout of an image:
  // - VK_IMAGE_LAYOUT_UNDEFINED: Not usable by the GPU and the very first transition will discard
  // the pixels.
  // - VK_IMAGE_LAYOUT_PREINITIALIZED: Not usable by the GPU, but the first transition will preserve
  // the pixels.
  // There are few situations where it is necessary for the pixels to be preserved during the first
  // transition. One example, however, would be if you wanted to use an image as a staging image in
  // combination with the VK_IMAGE_TILING_LINEAR layout. In that case, you’d want to upload the
  // pixel data to it and then transition the image to be a transfer source without losing the data.
  // In our case, however, we’re first going to transition the image to be a transfer destination
  // and then copy pixel data to it from a buffer object, so we don’t need this property and can
  // safely use VK_IMAGE_LAYOUT_UNDEFINED.
  imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

  // The image is going to be used as destination for the buffer copy, so it should be set up as a
  // transfer destination. We also want to be able to access the image from the shader to color our
  // mesh, so the usage should include VK_IMAGE_USAGE_SAMPLED_BIT.
  imageInfo.usage = usage;

  imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

  // Relates to MSAA
  imageInfo.samples = msaaSamples;
  imageInfo.flags = 0;  // Optional

  VmaAllocationCreateInfo allocInfo{};
  allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
  allocInfo.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT;
  allocInfo.priority = 1.0f;

  if (vmaCreateImage(allocator, &imageInfo, &allocInfo, &image, &allocation, nullptr) !=
      VK_SUCCESS) {
    std::ostringstream o;
    o << "Unable to create image with the following VkImage usage(s): " << usage;
    throw_exception(o.str());
  }
}

VkImageView vps::createImageView(const VkDevice& device,
                                 const VkImage& image,
                                 VkFormat format,
                                 VkImageAspectFlags aspectFlags,
                                 uint32_t mipLevels) {
  VkImageViewCreateInfo viewInfo{};
  viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  viewInfo.image = image;
  viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
  viewInfo.format = format;
  viewInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
  viewInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
  viewInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
  viewInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
  viewInfo.subresourceRange.aspectMask = aspectFlags;
  viewInfo.subresourceRange.baseMipLevel = 0;
  viewInfo.subresourceRange.levelCount = mipLevels;
  viewInfo.subresourceRange.baseArrayLayer = 0;
  viewInfo.subresourceRange.layerCount = 1;

  VkImageView imageView;
  if (vkCreateImageView(device, &viewInfo, nullptr, &imageView) != VK_SUCCESS)
    throw_exception("failed to create image view!");

  return imageView;
}

void vps::createImageViews(const VkDevice& device,
                           const std::vector<VkImage>& images,
                           VkFormat format,
                           VkImageAspectFlags aspectFlags,
                           uint32_t mipLevels,
                           std::vector<VkImageView>& imageViews) {
  imageViews.resize(images.size());
  for (size_t i = 0; i < images.size(); i++)
    imageViews[i] = createImageView(device, images[i], format, aspectFlags, mipLevels);
}

void vps::copyBuffer(const VkCommandBuffer& cmdBuffer,
                     VkBuffer srcBuffer,
                     VkBuffer dstBuffer,
                     VkDeviceSize size,
                     VkDeviceSize srcOffset,
                     VkDeviceSize dstOffset) {
  VkBufferCopy copyRegion{};
  copyRegion.srcOffset = srcOffset;
  copyRegion.dstOffset = dstOffset;
  copyRegion.size = size;
  vkCmdCopyBuffer(cmdBuffer, srcBuffer, dstBuffer, 1, &copyRegion);
}

void vps::copyBufferToImage(const VkCommandBuffer& cmdBuffer,
                            VkBuffer buffer,
                            VkImage image,
                            uint32_t width,
                            uint32_t height,
                            VkDeviceSize bufferOffset,
                            VkOffset3D imageOffset) {
  // The bufferOffset specifies the byte offset in the buffer at which the pixel values start. The
  // bufferRowLength and bufferImageHeight fields specify how the pixels are laid out in memory. For
  // example, you could have some padding bytes between rows of the image. Specifying 0 for both
  // indicates that the pixels are simply tightly packed like they are in our case.
  VkBufferImageCopy region{};
  region.bufferOffset = bufferOffset;
  region.bufferRowLength = 0;
  region.bufferImageHeight = 0;

  // The imageSubresource, imageOffset and imageExtent fields
  // indicate to which part of the image we want to copy the pixels.
  region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  region.imageSubresource.mipLevel = 0;
  region.imageSubresource.baseArrayLayer = 0;
  region.imageSubresource.layerCount = 1;
  region.imageOffset = imageOffset;
  region.imageExtent = {width, height, 1};

  // The fourth parameter indicates which layout the image is currently using. I’m assuming here
  // that the image has already been transitioned to the layout that is optimal for copying pixels
  // to. Right now we’re only copying one chunk of pixels to the whole image, but it’s possible to
  // specify an array of VkBufferImageCopy to perform many different copies from this buffer to the
  // image in one operation.
  vkCmdCopyBufferToImage(cmdBuffer, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1,
                         &region);
}

VkShaderModule vps::createShaderModule(const Device& device, const std::vector<char>& code) {
  VkShaderModuleCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  createInfo.codeSize = code.size();

  // One catch is that the bytecode pointer is a uint32_t pointer rather than a char pointer.
  // Therefore we will need to cast the pointer with reinterpret_cast as shown below. When you
  // perform a cast like this, you also need to ensure that the data satisfies the alignment
  // requirements of uint32_t. Lucky for us, the data is stored in an std::vector where the default
  // allocator already ensures that the data satisfies the worst case alignment requirements.
  createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

  VkShaderModule shaderModule;
  if (vkCreateShaderModule(device.device, &createInfo, nullptr, &shaderModule) != VK_SUCCESS)
    throw_exception("failed to create shader module!");

  return shaderModule;
}