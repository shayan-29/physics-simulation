#include "graphics/texture.hpp"

Texture::~Texture() {
  destroy();
}

// Texture& Texture::operator=(Texture&& other) {
//   if (this != &other) {
//     textureImage = std::move(other.textureImage);
//     sampler = std::move(other.sampler);
//   }

//   return *this;
// }

void Texture::destroy() {
  sampler.reset();
  textureImage.reset();
}

VkDescriptorImageInfo Texture::getImageInfo() {
  VkDescriptorImageInfo imageInfo{};
  imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  imageInfo.imageView = textureImage->imageView;
  imageInfo.sampler = sampler->sampler;
  return imageInfo;
}
