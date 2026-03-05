#include "graphics/texture-image.hpp"

#include <memory>

#include "StbImageUsage.hpp"
#include "helpers/one-time-command-buffer.hpp"
#include "utils/exception.hpp"
#include "utils/file.hpp"
#include "utils/image.hpp"
#include "utils/memory.hpp"

TextureImage::TextureImage(const Device& device,
                           const CommandPool& graphicsCommandPool,
                           const std::filesystem::path& imagePath)
    : device(device) {
  // Loading in the texture file
  int texWidth, texHeight, texChannels;
  auto pixels = stbi_load(vps::toAbsolutePath(imagePath).string().c_str(), &texWidth, &texHeight,
                          &texChannels, STBI_rgb_alpha);
  if (!pixels)
    throw_exception("failed to load texture image!");

  VkDeviceSize imageSize = texWidth * texHeight * 4;

  // This calculates the number of levels in the mip chain. The max function selects the largest
  // dimension. The log2 function calculates how many times that dimension can be divided by 2. The
  // floor function handles cases where the largest dimension is not a power of 2. 1 is added so
  // that the original image has a mip level.
  mipLevels = (uint32_t)(std::floor(std::log2(std::max(texWidth, texHeight)))) + 1;

  // Creating a staging buffer to temporarily store the pixel data into
  VkBuffer stagingBuffer;
  VmaAllocation stagingAllocation;
  vps::createBuffer(
      device.allocator, imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, stagingBuffer,
      stagingAllocation,
      VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT);
  vmaCopyMemoryToAllocation(device.allocator, pixels, stagingAllocation, 0, imageSize);

  // Clean up the original pixel array
  stbi_image_free(pixels);

  vps::createImage(device.allocator, texWidth, texHeight, mipLevels, VK_SAMPLE_COUNT_1_BIT,
                   VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_TILING_OPTIMAL,
                   VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                       VK_IMAGE_USAGE_SAMPLED_BIT,
                   image, imageAllocation);

  OneTimeCommandBuffer(device, graphicsCommandPool, [=, &device](VkCommandBuffer& commandBuffer) {
    // The next step is to copy the staging buffer to the texture image. This
    // involves two steps:
    // - Transition the texture image to VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
    // - Execute the buffer to image copy operation
    // More details on this can be found at:
    // https://docs.vulkan.org/tutorial/latest/06_Texture_mapping/00_Images.html#_transition_barrier_masks
    // TODO: Make this asynchronous
    // NOTE: The following functions must use the same command buffer
    vps::transitionImageLayout(commandBuffer, image, VK_FORMAT_R8G8B8A8_SRGB,
                               VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               mipLevels);

    vps::copyBufferToImage(commandBuffer, stagingBuffer, image, (uint32_t)(texWidth),
                           (uint32_t)(texHeight));

    vps::generateMipmaps(device, commandBuffer, image, VK_FORMAT_R8G8B8A8_SRGB, texWidth, texHeight,
                         mipLevels);
  });

  vmaDestroyBuffer(device.allocator, stagingBuffer, stagingAllocation);

  imageView = vps::createImageView(device.device, image, VK_FORMAT_R8G8B8A8_SRGB,
                                   VK_IMAGE_ASPECT_COLOR_BIT, mipLevels);
}

TextureImage::~TextureImage() {
  destroy();
}

// TextureImage& TextureImage::operator=(TextureImage&& other) {
//   if (this != &other) {
//     mipLevels = other.mipLevels;
//     image = other.image;
//     imageAllocation = other.imageAllocation;
//     imageView = other.imageView;

//     other.image = nullptr;
//     other.imageAllocation = nullptr;
//     other.imageView = nullptr;
//   }

//   return *this;
// }

// TextureImage::TextureImage(const TextureImage& other) : device(device) {
//   *this = other;
// }

// TextureImage& TextureImage::operator=(const TextureImage& other) {
//   if (this != &other) {
//     image = other.image;
//     imageAllocation = other.imageAllocation;
//     imageView = other.imageView;
//   }

//   return *this;
// }

void TextureImage::destroy() {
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
