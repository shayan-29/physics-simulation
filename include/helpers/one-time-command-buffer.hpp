#ifndef GRAPHICS_HELPERS_ONE_TIME_COMMAND_BUFFER_HPP
#define GRAPHICS_HELPERS_ONE_TIME_COMMAND_BUFFER_HPP

#include <functional>

#include "command-buffers.hpp"

class OneTimeCommandBuffer : protected CommandBuffers {
 public:
  /**
   * @brief Quickly creates and starts up a single command buffer to submit records to. The command
   * buffer is ends and is deallocated whenever this object goes out of scope
   *
   * @param device
   * @param commandPool
   */
  OneTimeCommandBuffer(const Device& device,
                       const CommandPool& commandPool,
                       const std::function<void(VkCommandBuffer&)>& commands);
};

#endif
