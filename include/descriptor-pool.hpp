#pragma once
#ifndef DESCRIPTOR_POOL_HPP
#define DESCRIPTOR_POOL_HPP

#include <vulkan/vulkan_core.h>
#include <functional>
#include <vector>

class DescriptorPool {
 public:
  VkDescriptorPool descriptorPool;

  DescriptorPool(
      const VkDevice& device,
      uint32_t descriptorCount,
      const std::function<std::vector<VkDescriptorPoolSize>()>& descriptorPoolSizeAllocator);
  ~DescriptorPool();

  void destroy();

 private:
  const VkDevice& device;
};

#endif
