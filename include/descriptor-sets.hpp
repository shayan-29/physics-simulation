#ifndef DESCRIPTOR_SETS_HPP
#define DESCRIPTOR_SETS_HPP

#include <functional>
#include <vector>

#include "descriptor-pool.hpp"
#include "descriptor-set-layout.hpp"
#include "device.hpp"

class DescriptorSets {
 public:
  /**
   * @brief Allocates a `count` number of descriptor sets
   *
   * @param device
   * @param descriptorPool The descriptor pool to allocate the descriptor sets from
   * @param descriptorSetLayout The layout these descriptor sets are based off
   * @param count The number of descriptor sets to allocate
   * @param descriptorSetUpdater A function that is used to update each descriptor set with the
   * actual buffer data that it references. This function passes the index of the current descriptor
   * set that is being updated (i.e., the index from `this.descriptorSets`) and a constant
   * reference to the current descriptor set itself. NOTE: At the end of this function, be sure to
   * invoke `vkUpdateDescriptorSets` to apply the update onto the given descriptor set
   */
  DescriptorSets(const Device& device,
                 const DescriptorPool& descriptorPool,
                 const DescriptorSetLayout& descriptorSetLayout,
                 uint32_t count,
                 const std::function<void(uint32_t, const VkDescriptorSet&)>& descriptorSetUpdater);

  std::vector<VkDescriptorSet> descriptorSets;
};

#endif
