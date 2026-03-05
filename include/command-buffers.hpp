#pragma once
#ifndef COMMAND_BUFFER_HPP
#define COMMAND_BUFFER_HPP

#include <vulkan/vulkan_core.h>
#include <vector>

#include "command-pool.hpp"
#include "device.hpp"
#include "physics/compute-pipeline.hpp"

class CommandBuffers {
 public:
  std::vector<VkCommandBuffer> commandBuffers;

  /**
   * @brief Constructs vulkan command buffers from the given `commandPool`
   *
   * @param device An instance of *Device*
   * @param commandPool An instance of *CommandPool* that will be used to allocate the command
   * buffers
   * @param numOfCommandBuffers The number of command buffers to create
   */
  CommandBuffers(const Device& device,
                 const CommandPool& commandPool,
                 uint32_t numOfCommandBuffers);

  /** @brief writes the graphics commands we want to execute into a command buffer.  */
  void recordComputeCommandBuffer(const ComputePipeline& computePipeline,
                                  const VkCommandBuffer& commandBuffer,
                                  const VkDescriptorSet& computeDescriptorSet,
                                  uint32_t groupCountX,
                                  uint32_t groupCountY,
                                  uint32_t groupCountZ);

 protected:
  const Device& device;
  const CommandPool& commandPool;
};

#endif
