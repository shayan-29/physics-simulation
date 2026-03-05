#ifndef DESCRIPTOR_SET_LAYOUT
#define DESCRIPTOR_SET_LAYOUT

#include <vulkan/vulkan_core.h>
#include <vector>

#include "device.hpp"

class DescriptorSetLayout {
 public:
  /**
   * @brief The descriptor set layout specifies the types of resources that are going to be accessed
   * by the pipeline, just like a render pass specifies the types of attachments that will be
   * accessed.
   */
  VkDescriptorSetLayout descriptorSetLayout;

  DescriptorSetLayout(const Device& device,
                      std::vector<VkDescriptorSetLayoutBinding> (*layoutBinder)());
  ~DescriptorSetLayout();

  void destroy();

 protected:
  const Device& device;
};

#endif
