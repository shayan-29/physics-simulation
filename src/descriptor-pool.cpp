#include "descriptor-pool.hpp"

#include "utils/exception.hpp"

DescriptorPool::DescriptorPool(
    const VkDevice& device,
    uint32_t maxSets,
    const std::function<std::vector<VkDescriptorPoolSize>()>& descriptorPoolSizeAllocator)
    : device(device) {
  auto poolSizes = descriptorPoolSizeAllocator();

  VkDescriptorPoolCreateInfo poolInfo{};
  poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
  poolInfo.poolSizeCount = (uint32_t)(poolSizes.size());
  poolInfo.pPoolSizes = poolSizes.data();
  poolInfo.maxSets = maxSets;

  if (vkCreateDescriptorPool(device, &poolInfo, nullptr, &descriptorPool) != VK_SUCCESS)
    throw_exception("failed to create descriptor pool!");
}

DescriptorPool::~DescriptorPool() {
  destroy();
}

// DescriptorPool::DescriptorPool(const DescriptorPool& other) : device(other.device) {
//   *this = other;
// }

// DescriptorPool& DescriptorPool::operator=(const DescriptorPool& other) {
//   if (this != &other) {
//     descriptorPool = other.descriptorPool;
//   }
//   return *this;
// }

void DescriptorPool::destroy() {
  if (device != nullptr && descriptorPool != nullptr) {
    vkDestroyDescriptorPool(device, descriptorPool, nullptr);
    descriptorPool = nullptr;
  }
}
