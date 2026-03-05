#include "graphics/image-attachment.hpp"

#include "utils/exception.hpp"
#include "utils/image.hpp"
#include "utils/memory.hpp"

ImageAttachment::ImageAttachment(const Device& device,
                                 const SwapChain& swapChain,
                                 VkFormat format,
                                 VkImageUsageFlags usage,
                                 VkImageAspectFlags aspectFlags,
                                 uint32_t mipLevels,
                                 VkImageTiling tiling)
    : device(device), swapChain(swapChain) {
  vps::createImage(device.allocator, swapChain.swapChainExtent.width,
                   swapChain.swapChainExtent.height, 1, device.msaaSamples, format,
                   VK_IMAGE_TILING_OPTIMAL, usage, image, imageAllocation);
  imageView = vps::createImageView(device.device, image, format, aspectFlags, 1);
}

ImageAttachment::~ImageAttachment() {
  destroy();
}

// ImageAttachment::ImageAttachment(const ImageAttachment& other)
//     : device(other.device), swapChain(other.swapChain) {
//   *this = other;
// }

// ImageAttachment& ImageAttachment::operator=(const ImageAttachment& other) {
//   if (this != &other) {
//     image = other.image;
//     imageAllocation = other.imageAllocation;
//     imageView = other.imageView;
//   }

//   return *this;
// }

void ImageAttachment::destroy() {
  if (device.device != nullptr && device.allocator != nullptr) {
    if (imageView != nullptr) {
      vkDestroyImageView(device.device, imageView, nullptr);
      imageView = nullptr;
    }

    if (image != nullptr && imageAllocation != nullptr) {
      vmaDestroyImage(device.allocator, image, imageAllocation);
      image = nullptr;
      imageAllocation = nullptr;
    }
  }
}
