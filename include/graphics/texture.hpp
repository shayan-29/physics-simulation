#ifndef GRAPHICS_TEXTURE_HPP
#define GRAPHICS_TEXTURE_HPP

#include <filesystem>

#include "command-pool.hpp"
#include "device.hpp"
#include "graphics/sampler.hpp"
#include "graphics/texture-image.hpp"

class Texture {
 public:
  std::unique_ptr<TextureImage> textureImage;
  std::unique_ptr<Sampler> sampler;

  Texture(std::unique_ptr<TextureImage>& t, std::unique_ptr<Sampler>& s)
      : textureImage(std::move(t)), sampler(std::move(s)) {}

  /**
   * @brief Construct a new Texture object for a 3D model
   *
   * @param device
   * @param graphicsCommandPool
   * @param path The path to the texture file
   */
  Texture(const Device& device,
          const CommandPool& graphicsCommandPool,
          const std::filesystem::path& path)
      : textureImage(std::make_unique<TextureImage>(device, graphicsCommandPool, path)),
        sampler(std::make_unique<Sampler>(device)) {}

  ~Texture();

  void destroy();

  VkDescriptorImageInfo getImageInfo();
};

#endif
