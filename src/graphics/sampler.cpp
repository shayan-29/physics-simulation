#include "graphics/sampler.hpp"
#include "utils/exception.hpp"

Sampler::Sampler(const Device& device) : device(device) {
  VkSamplerCreateInfo samplerInfo{};
  samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;

  // To quickly understand what each property represents, see:
  // https://docs.vulkan.org/tutorial/latest/06_Texture_mapping/01_Image_view_and_sampler.html#_samplers
  samplerInfo.magFilter = VK_FILTER_LINEAR;
  samplerInfo.minFilter = VK_FILTER_LINEAR;

  samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
  samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
  samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;

  samplerInfo.anisotropyEnable = VK_TRUE;

  VkPhysicalDeviceProperties properties{};
  vkGetPhysicalDeviceProperties(device.physicalDevice, &properties);
  samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;

  samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;

  samplerInfo.unnormalizedCoordinates = VK_FALSE;

  samplerInfo.compareEnable = VK_FALSE;
  samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;

  samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
  samplerInfo.minLod = 0.0f;  // Optional
  samplerInfo.maxLod = VK_LOD_CLAMP_NONE;
  samplerInfo.mipLodBias = 0.0f;  // Optional

  if (vkCreateSampler(device.device, &samplerInfo, nullptr, &sampler) != VK_SUCCESS)
    throw_exception("failed to create sampler!");
}

Sampler::~Sampler() {
  destroy();
}

// Sampler::Sampler(const Sampler& other) : device(other.device) {
//   *this = other;
// }

// Sampler& Sampler::operator=(const Sampler& other) {
//   if (this != &other) {
//     sampler = other.sampler;
//   }
//   return *this;
// }

void Sampler::destroy() {
  if (device.device != nullptr && sampler != nullptr) {
    vkDestroySampler(device.device, sampler, nullptr);
    sampler = nullptr;
  }
}
