#include "descriptor-sets.hpp"

#include "utils/exception.hpp"

DescriptorSets::DescriptorSets(
    const Device& device,
    const DescriptorPool& descriptorPool,
    const DescriptorSetLayout& descriptorSetLayout,
    uint32_t count,
    const std::function<void(uint32_t, const VkDescriptorSet&)>& descriptorSetUpdater) {
  descriptorSets.resize(count);

  // Each descriptor set needs a copy of the descriptor layout it is based off of
  std::vector<VkDescriptorSetLayout> layouts(count, descriptorSetLayout.descriptorSetLayout);

  // Creating the descriptor sets
  VkDescriptorSetAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
  allocInfo.descriptorPool = descriptorPool.descriptorPool;
  allocInfo.descriptorSetCount = count;
  allocInfo.pSetLayouts = layouts.data();

  if (vkAllocateDescriptorSets(device.device, &allocInfo, descriptorSets.data()) != VK_SUCCESS)
    throw_exception("failed to allocate descriptor sets!");

  // Configuring each desciptor set that was just created
  for (uint32_t i = 0; i < count; i++)
    descriptorSetUpdater(i, descriptorSets[i]);
}