#include "command-pool.hpp"
#include "helpers/queue-family.hpp"
#include "utils/exception.hpp"

CommandPool::CommandPool(const Device& device,
                         uint32_t queueFamilyIndex,
                         const VkCommandPoolCreateFlags& flags)
    : device(device) {
  // Creating the command pool
  VkCommandPoolCreateInfo poolInfo{};
  poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  poolInfo.flags = flags;

  poolInfo.queueFamilyIndex = queueFamilyIndex;

  if (vkCreateCommandPool(device.device, &poolInfo, nullptr, &commandPool) != VK_SUCCESS)
    throw_exception("failed to create command pool!");
}

CommandPool::~CommandPool() {
  destroy();
}

void CommandPool::destroy() {
  if (device.device != nullptr && commandPool != nullptr) {
    // NOTE: Command buffers created from this command pool will be automatically freed when the
    // command pool is destroyed, so we don’t need to explicitly clean up the command buffers
    vkDestroyCommandPool(device.device, commandPool, nullptr);
    commandPool = nullptr;
  }
}
