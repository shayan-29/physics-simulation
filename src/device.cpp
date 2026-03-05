#include "device.hpp"
#include <vulkan/vulkan_core.h>

#include <iostream>
#include <set>

#include "graphics/swap-chain.hpp"
#include "helpers/queue-family.hpp"
#include "instance.hpp"
#include "utils/exception.hpp"

#ifdef NDEBUG
const bool debugMode = false;
#else
const bool debugMode = true;
#endif

#ifdef __APPLE__
const bool isMacos = true;
#else
const bool isMacos = false;
#endif

Device::Device(const VkSurfaceKHR& surface) : surface(surface) {
  if (isMacos)
    deviceExtensions.push_back("VK_KHR_portability_subset");

  selectPhysicalDevice();

  // Fetching the desired queue families, submitting their indices to a createInfo struct, and
  // specifying that we only want 1 queue for each queue family (the current drivers only let
  // you create a small number of queues for each queue family and you really only need 1)
  QueueFamilyIndices indices = vps::findQueueFamilies(physicalDevice, surface);
  std::set<uint32_t> uniqueQueueFamilies = {indices.graphicsAndComputeFamily.value(),
                                            indices.presentFamily.value()};
  std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;

  // Vulkan lets you assign priorities to queues to influence the scheduling of command buffer
  // execution using floating point numbers between 0.0 and 1.0. This is required even if there is
  // only a single queue
  float queuePriority = 1.0f;
  for (uint32_t queueFamily : uniqueQueueFamilies) {
    VkDeviceQueueCreateInfo queueCreateInfo{};
    queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueCreateInfo.queueFamilyIndex = queueFamily;
    queueCreateInfo.queueCount = 1;
    queueCreateInfo.pQueuePriorities = &queuePriority;
    queueCreateInfos.push_back(queueCreateInfo);
  }

  // Specifying the device feature we will like to use from the device.
  VkPhysicalDeviceFeatures deviceFeatures{};
  deviceFeatures.samplerAnisotropy = VK_TRUE;
  deviceFeatures.sampleRateShading = VK_TRUE;  // enable sample shading feature for the device

  // The createInfo for our logical device
  VkDeviceCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  createInfo.queueCreateInfoCount = (uint32_t)(queueCreateInfos.size());
  createInfo.pQueueCreateInfos = queueCreateInfos.data();
  createInfo.pEnabledFeatures = &deviceFeatures;

  // creating a logical device is similar to creating a Vulkan instance, where we pass in the
  // desired *global* extensions and validation layers our application needs and then we create the
  // instance, but for logical devices, we instead specify the device specific extensions and
  // validation layers we need and then create the device.
  createInfo.enabledExtensionCount = (uint32_t)(deviceExtensions.size());
  createInfo.ppEnabledExtensionNames = deviceExtensions.data();

  // Previous implementations of Vulkan made a distinction between instance and device specific
  // validation layers, but this is no longer the case. That means that the enabledLayerCount and
  // ppEnabledLayerNames fields of VkDeviceCreateInfo are ignored by up-to-date implementations.
  // However, it is still a good idea to set them anyway to be compatible with older implementations
  if (debugMode) {
    createInfo.enabledLayerCount = (uint32_t)(VALIDATION_LAYERS.size());
    createInfo.ppEnabledLayerNames = VALIDATION_LAYERS.data();
  } else
    createInfo.enabledLayerCount = 0;

  // Creating the logical device of the physical device
  if (vkCreateDevice(physicalDevice, &createInfo, nullptr, &device) != VK_SUCCESS)
    throw_exception("failed to create logical device!");

  // Creating the VulkanMemoryAllocator object
  VmaAllocatorCreateInfo allocatorCreateInfo = {};
  allocatorCreateInfo.flags = VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT;
  allocatorCreateInfo.vulkanApiVersion = VK_API_VERSION_1_3;
  allocatorCreateInfo.physicalDevice = physicalDevice;
  allocatorCreateInfo.device = device;
  allocatorCreateInfo.instance = vps::getInstance();
  vmaCreateAllocator(&allocatorCreateInfo, &allocator);

  // We can use the `vkGetDeviceQueue` function to retrieve the queues for each queue family. The
  // parameters are the logical device, the target queue family, the queue index and a pointer to
  // the variable to store the queue handle in. Because we’re only creating a single queue from each
  // family, we’ll simply use index 0
  vkGetDeviceQueue(device, indices.graphicsAndComputeFamily.value(), 0, &graphicsQueue);
  vkGetDeviceQueue(device, indices.graphicsAndComputeFamily.value(), 0, &computeQueue);
  vkGetDeviceQueue(device, indices.presentFamily.value(), 0, &presentQueue);
}

Device::~Device() {
  destroy();
}

// Device::Device(const Device& other) : surface(surface) {
//   *this = other;
// }

// Device& Device::operator=(const Device& other) {
//   if (this != &other) {
//     device = other.device;
//     physicalDevice = other.physicalDevice;
//     graphicsQueue = other.graphicsQueue;
//     presentQueue = other.presentQueue;
//     computeQueue = other.computeQueue;
//     allocator = other.allocator;
//   }
//   return *this;
// }

void Device::destroy() {
  if (allocator != nullptr) {
    vmaDestroyAllocator(allocator);
    allocator = nullptr;
  }

  if (device != nullptr) {
    vkDestroyDevice(device, nullptr);
    device = nullptr;
  }
}

bool Device::checkDeviceExtensionSupport(const VkPhysicalDevice device) {
  // Querying the extensions this device supports
  uint32_t extensionCount;
  vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);
  std::vector<VkExtensionProperties> availableExtensions(extensionCount);
  vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount,
                                       availableExtensions.data());

  // Creating a unique set of the device extensions our application needs
  std::set<std::string> requiredExtensions(deviceExtensions.begin(), deviceExtensions.end());

  for (const auto& extension : availableExtensions)
    requiredExtensions.erase(extension.extensionName);

  return requiredExtensions.empty();
}

bool Device::isDeviceSuitable(const VkPhysicalDevice device) {
  QueueFamilyIndices indices = vps::findQueueFamilies(device, surface);
  bool extensionsSupported = checkDeviceExtensionSupport(device);

  bool isSwapChainAdequate = false;
  if (extensionsSupported) {
    SwapChain::SwapChainSupportDetails swapChainSupport =
        SwapChain::querySwapChainSupport(device, surface);
    isSwapChainAdequate =
        !swapChainSupport.formats.empty() && !swapChainSupport.presentModes.empty();
  }

  VkPhysicalDeviceFeatures supportedFeatures;
  vkGetPhysicalDeviceFeatures(device, &supportedFeatures);

  VkPhysicalDeviceProperties physicalDeviceProperties;
  vkGetPhysicalDeviceProperties(device, &physicalDeviceProperties);

  return indices.isComplete() && extensionsSupported && isSwapChainAdequate &&
         supportedFeatures.samplerAnisotropy &&
         (physicalDeviceProperties.deviceType != VK_PHYSICAL_DEVICE_TYPE_CPU &&
          physicalDeviceProperties.deviceType != VK_PHYSICAL_DEVICE_TYPE_OTHER);
}

uint8_t Device::getDeviceTypeRank(VkPhysicalDevice physicalDevice) {
  VkPhysicalDeviceProperties physicalDeviceProperties;
  vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);

  if (physicalDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_OTHER)
    return 0;
  if (physicalDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU)
    return 1;
  if (physicalDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
    return 2;
  if (physicalDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU)
    return 3;
  if (physicalDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
    return 4;
}

void Device::selectPhysicalDevice() {
  // Retrieving the number of vulkan-supported devices in the system
  uint32_t deviceCount = 0;
  vkEnumeratePhysicalDevices(vps::getInstance(), &deviceCount, nullptr);

  if (deviceCount == 0)
    throw_exception("failed to find devices with Vulkan support!");

  // Retrieving the physicalDevices that support Vulkan
  std::vector<VkPhysicalDevice> physicalDevices(deviceCount);
  vkEnumeratePhysicalDevices(vps::getInstance(), &deviceCount, physicalDevices.data());

  // Selecting the most desirable, suitable device
  uint8_t currRank = 0;
  for (const auto& physicalDev : physicalDevices) {
    if (isDeviceSuitable(physicalDev)) {
      uint8_t rank = getDeviceTypeRank(physicalDev);
      if (rank >= currRank) {
        currRank = rank;
        msaaSamples = getMaxUsableSampleCount(physicalDev);
        physicalDevice = physicalDev;
      }
    }
  }

  // If physicalDevice is still null, that means the code couldn't find any suitable devices in the
  // system
  if (physicalDevice == VK_NULL_HANDLE) {
    throw_exception("failed to find a suitable device!");
  } else if (debugMode == true) {
    VkPhysicalDeviceProperties physicalDeviceProperties;
    vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);
    std::cout << "Target device: " << physicalDeviceProperties.deviceName << std::endl;
  }
}

VkSampleCountFlagBits Device::getMaxUsableSampleCount(VkPhysicalDevice physicalDevice) {
  VkPhysicalDeviceProperties physicalDeviceProperties;
  vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);

  VkSampleCountFlags counts = physicalDeviceProperties.limits.framebufferColorSampleCounts &
                              physicalDeviceProperties.limits.framebufferDepthSampleCounts;

  if (counts & VK_SAMPLE_COUNT_64_BIT)
    return VK_SAMPLE_COUNT_64_BIT;
  if (counts & VK_SAMPLE_COUNT_32_BIT)
    return VK_SAMPLE_COUNT_32_BIT;
  if (counts & VK_SAMPLE_COUNT_16_BIT)
    return VK_SAMPLE_COUNT_16_BIT;
  if (counts & VK_SAMPLE_COUNT_8_BIT)
    return VK_SAMPLE_COUNT_8_BIT;
  if (counts & VK_SAMPLE_COUNT_4_BIT)
    return VK_SAMPLE_COUNT_4_BIT;
  if (counts & VK_SAMPLE_COUNT_2_BIT)
    return VK_SAMPLE_COUNT_2_BIT;

  return VK_SAMPLE_COUNT_1_BIT;
}
