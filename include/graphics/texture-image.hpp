#ifndef GRAPHICS_TEXTURE_IMAGE_HPP
#define GRAPHICS_TEXTURE_IMAGE_HPP

#include <vulkan/vulkan_core.h>
#include <filesystem>

#include "VmaUsage.hpp"
#include "command-pool.hpp"
#include "device.hpp"

class TextureImage {
 public:
  // See https://docs.vulkan.org/tutorial/latest/09_Generating_Mipmaps.html#_image_creation
  uint32_t mipLevels;
  VkImage image;
  VmaAllocation imageAllocation;
  VkImageView imageView;

  TextureImage(const Device& device,
               const CommandPool& commandPool,
               const std::filesystem::path& imagePath);
  ~TextureImage();

  void destroy();

 private:
  const Device& device;
};

#endif