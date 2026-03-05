#include "helpers/one-time-command-buffer.hpp"

OneTimeCommandBuffer::OneTimeCommandBuffer(const Device& device,
                                           const CommandPool& commandPool,
                                           const std::function<void(VkCommandBuffer&)>& commands)
    : CommandBuffers(device, commandPool, 1) {
  VkCommandBuffer commandBuffer = commandBuffers.at(0);

  // Beginning our single command buffer
  VkCommandBufferBeginInfo beginInfo{};
  beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  vkBeginCommandBuffer(commandBuffer, &beginInfo);

  commands(commandBuffer);

  // Ending the command buffer
  vkEndCommandBuffer(commandBuffer);

  // Waiting for the graphicsQueue
  VkSubmitInfo submitInfo{};
  submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &commandBuffer;
  vkQueueSubmit(device.graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
  vkQueueWaitIdle(device.graphicsQueue);

  vkFreeCommandBuffers(device.device, commandPool.commandPool, 1, &commandBuffer);
}
