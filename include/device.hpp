#pragma once
#ifndef DEVICE_HPP
#define DEVICE_HPP

#include <vulkan/vulkan_core.h>
#include <vector>

#include "VmaUsage.hpp"

class Device {
 public:
  /* Handle containing the logical device that will be used to interface with the desired physical
   * device */
  VkDevice device;

  /* Handle representing the graphics card we select */
  VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;

  /** Handle to interact with the single queue we specified for the graphics* queue family that was
   * created from our logical device `device` */
  VkQueue graphicsQueue;

  /** Handle to interact with the single queue we specified for the presentation queue family that
   * was created from our logical device `device` */
  VkQueue presentQueue;

  VkQueue computeQueue;

  /**
   * @brief Handle to the VulkanMemoryAllocator object that we'll use to allocate memory for
   * buffers
   *
   * The way this works is that this allocator is created for each device, and whenever we want to
   * allocate memory on the device, we create a `VmaAllocation` object from this allocator. This
   * allocation object represents block(s) of memories that are allocated from the allocator. You
   * can create as many allocation objects as you like, and each allocation is set at its own offset
   * and has its own block(s) of memory separate from the other allocations.
   *
   * In other words, you create an allocator for a device and create allocations from the allocator
   * to write data to.
   */
  VmaAllocator allocator;

  /** The number of samples the hardware supports for multi-sampling anti-aliasing */
  VkSampleCountFlagBits msaaSamples = VK_SAMPLE_COUNT_1_BIT;

  Device(const VkSurfaceKHR& surface);
  ~Device();

  void destroy();

 private:
  const VkSurfaceKHR& surface;

  /** The extensions that a given device needs to support in order to run this application */
  std::vector<const char*> deviceExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

  /**
   * Checks if a given physical device supports all of the requried device
   * extensions this app needs.
   */
  bool checkDeviceExtensionSupport(const VkPhysicalDevice device);

  bool isDeviceSuitable(const VkPhysicalDevice device);

  // Selects the ideal physical device to run the application on
  void selectPhysicalDevice();

  // Gives a rank to the given device based on its type. The higher the rank, the more preferrable
  // the device is for this application
  uint8_t getDeviceTypeRank(VkPhysicalDevice device);

  // Returns the maximum sample count the given physicalDevice supports for MSAA
  VkSampleCountFlagBits getMaxUsableSampleCount(VkPhysicalDevice physicalDevice);
};

#endif