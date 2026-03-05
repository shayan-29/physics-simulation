#include "helpers/queue-family.hpp"

#include <vector>

QueueFamilyIndices vps::findQueueFamilies(const VkPhysicalDevice device,
                                          const VkSurfaceKHR surface) {
  QueueFamilyIndices indices;

  // Querying the queue families that the given device supports
  uint32_t queueFamilyCount = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);
  std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
  vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

  // We need to check if the device supports the required queue families
  int i = 0;
  for (const auto& queueFamily : queueFamilies) {
    // Checking if the device supports the presentation queue family
    VkBool32 presentSupport = false;
    vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentSupport);
    if (presentSupport)
      indices.presentFamily = i;

    // Using the bitwise and operation to check if `queueFamily` *contains* the graphics queue
    // family bit
    if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT)
      indices.graphicsFamily = i;

    if (queueFamily.queueFlags & VK_QUEUE_COMPUTE_BIT)
      indices.computeFamily = i;

    if ((queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) &&
        (queueFamily.queueFlags & VK_QUEUE_COMPUTE_BIT))
      indices.graphicsAndComputeFamily = i;

    if (indices.isComplete())
      break;

    i++;
  }

  return indices;
}