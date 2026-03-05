#pragma once
#ifndef GRAPHICS_HELPERS_QUEUE_FAMILY_H
#define GRAPHICS_HELPERS_QUEUE_FAMILY_H

#include <vulkan/vulkan_core.h>
#include <optional>

/**
 * Contains the indices of the queue families this application needs.
 *
 * The indices are represented by the std::optional data structure, which is a wrapper that contains
 * no value until you assign something to it. At any point you can query if it contains a value or
 * not by calling its `has_value()` member function. The reason we're using this data structure is
 * because the logic we want to follow is:
 * - If the device does NOT support a queue family => its corresponding property inside this struct
 * will stay unassigned
 * * If the device does support a queue family => the queue family's index will be stored inside its
 * corresponding property in this struct */
struct QueueFamilyIndices {
  /* The index of the queue family for drawing graphics */
  std::optional<uint32_t> graphicsFamily;

  /* The index of the queue family for presenting images to a surface */
  std::optional<uint32_t> presentFamily;

  std::optional<uint32_t> computeFamily;

  std::optional<uint32_t> graphicsAndComputeFamily;

  bool isComplete() {
    return graphicsFamily.has_value() && presentFamily.has_value() && computeFamily.has_value() &&
           graphicsAndComputeFamily.has_value();
  }
};

namespace vps {
/**
 * Almost every operation in Vulkan, anything from drawing to uploading textures, requires commands
 * to be submitted to a queue. There are different types of queues that originate from different
 * queue families and each family of queues allows only a subset of commands. For example, there
 * could be a queue family that only allows processing of compute commands or one that only allows
 * memory transfer related commands.
 *
 * We need to check which queue families are supported by the device and which
 * one of these supports the commands that we want to use.
 */
QueueFamilyIndices findQueueFamilies(const VkPhysicalDevice device, const VkSurfaceKHR surface);
};  // namespace vps

#endif
