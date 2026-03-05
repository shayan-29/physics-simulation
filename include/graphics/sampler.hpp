#ifndef GRAPHICS_SAMPLER_HPP
#define GRAPHICS_SAMPLER_HPP

#include <vulkan/vulkan_core.h>
#include "device.hpp"

/**
 * @brief See [this
 * article](https://docs.vulkan.org/tutorial/latest/06_Texture_mapping/01_Image_view_and_sampler.html#_samplers)
 * for details on samplers
 */
class Sampler {
 public:
  VkSampler sampler;
  Sampler(const Device& device);
  ~Sampler();

  void destroy();

 private:
  const Device& device;
};

#endif
