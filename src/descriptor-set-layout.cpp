#include "descriptor-set-layout.hpp"

#include <array>
#include "utils/exception.hpp"

DescriptorSetLayout::DescriptorSetLayout(
    const Device& device,
    std::vector<VkDescriptorSetLayoutBinding> (*layoutBinder)())
    : device(device) {
  auto layoutBindings = layoutBinder();

  VkDescriptorSetLayoutCreateInfo layoutInfo{};
  layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
  layoutInfo.bindingCount = (uint32_t)layoutBindings.size();
  layoutInfo.pBindings = layoutBindings.data();

  if (vkCreateDescriptorSetLayout(device.device, &layoutInfo, nullptr, &descriptorSetLayout) !=
      VK_SUCCESS)
    throw_exception("failed to create physics descriptor set layout!");
}

DescriptorSetLayout::~DescriptorSetLayout() {
  destroy();
}

// DescriptorSetLayout::DescriptorSetLayout(const DescriptorSetLayout& other) : device(other.device)
// {
//   *this = other;
// }

// DescriptorSetLayout& DescriptorSetLayout::operator=(const DescriptorSetLayout& other) {
//   if (this != &other) {
//     descriptorSetLayout = other.descriptorSetLayout;
//   }
//   return *this;
// }

void DescriptorSetLayout::destroy() {
  if (device.device != nullptr && descriptorSetLayout != nullptr) {
    vkDestroyDescriptorSetLayout(device.device, descriptorSetLayout, nullptr);
    descriptorSetLayout = nullptr;
  }
}