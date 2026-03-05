#include "command-buffers.hpp"
#include "utils/exception.hpp"

CommandBuffers::CommandBuffers(const Device& device,
                               const CommandPool& commandPool,
                               uint32_t numOfCommandBuffers)
    : device(device), commandPool(commandPool) {
  // creating the command buffers
  commandBuffers.resize(numOfCommandBuffers);
  VkCommandBufferAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  allocInfo.commandPool = commandPool.commandPool;
  allocInfo.commandBufferCount = (uint32_t)commandBuffers.size();

  // The level parameter specifies if the allocated command buffers are primary or secondary command
  // buffers.
  // - VK_COMMAND_BUFFER_LEVEL_PRIMARY: Can be submitted to a queue for execution, but cannot be
  // called from other command buffers.
  // - VK_COMMAND_BUFFER_LEVEL_SECONDARY: Cannot be submitted directly, but can be called from
  // primary command buffers.
  // We won’t make use of the secondary command buffer functionality here, but you can imagine that
  // it’s helpful to reuse common operations from primary command buffers.
  allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  if (vkAllocateCommandBuffers(device.device, &allocInfo, commandBuffers.data()) != VK_SUCCESS)
    throw_exception("failed to allocate command buffers!");
}

// CommandBuffers::CommandBuffers(const CommandBuffers& other)
//     : device(other.device), commandPool(other.commandPool) {
//   *this = other;
// }

// CommandBuffers& CommandBuffers::operator=(const CommandBuffers& other) {
//   if (this != &other) {
//     commandBuffers = other.commandBuffers;
//   }
//   return *this;
// }

void CommandBuffers::recordComputeCommandBuffer(const ComputePipeline& computePipeline,
                                                const VkCommandBuffer& commandBuffer,
                                                const VkDescriptorSet& computeDescriptorSet,
                                                uint32_t groupCountX,
                                                uint32_t groupCountY,
                                                uint32_t groupCountZ) {
  VkCommandBufferBeginInfo beginInfo{};
  beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

  if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS)
    throw_exception("failed to begin recording compute command buffer!");

  vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, computePipeline.computePipeline);

  vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE,
                          computePipeline.pipelineLayout, 0, 1, &computeDescriptorSet, 0, nullptr);

  vkCmdDispatch(commandBuffer, groupCountX, groupCountY, groupCountZ);

  if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS)
    throw_exception("failed to record compute command buffer!");
}
