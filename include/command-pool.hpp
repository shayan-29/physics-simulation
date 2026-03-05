#pragma once
#ifndef COMMAND_POOL_HPP
#define COMMAND_POOL_HPP

#include <vulkan/vulkan_core.h>
#include <vector>

#include "device.hpp"

class CommandPool {
 public:
  /**
   * @brief We have to create a command pool before we can create command buffers. Command pools
   * manage the memory that is used to store the buffers and command buffers are allocated from
   * them.
   */
  VkCommandPool commandPool;

  /**
   * @brief Construct a new vulkan command pool
   *
   * @param device An instance of *Device*
   * @param queueFamilyIndex Command buffers are executed by submitting them onto one of the device
   * queues, like the graphics and presentation queues we retrieved. Each command pool can only
   * allocate command buffers that are submitted on a single type of queue. This parameter contains
   * the queue family index this command pool will submit its work to (his should usually be a
   * result of the `vps::findQueueFamilies` function)
   * @param flags  There are two possible flags for command pools:
   * - VK_COMMAND_POOL_CREATE_TRANSIENT_BIT: Hint that command buffers are rerecorded with new
   * commands very often (may change memory allocation behavior)
   * - VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT: Allow command buffers to be rerecorded
   * individually. Without this flag, they all have to be reset together.
   */
  CommandPool(const Device& device,
              uint32_t queueFamilyIndex,
              const VkCommandPoolCreateFlags& flags);
  ~CommandPool();

  void destroy();

 protected:
  const Device& device;
};

#endif
