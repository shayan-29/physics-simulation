#include "graphics/swap-chain.hpp"

#include <algorithm>  // Necessary for std::clamp
#include <limits>     // Necessary for std::numeric_limits

#include "VmaUsage.hpp"
#include "helpers/queue-family.hpp"
#include "utils/exception.hpp"
#include "utils/memory.hpp"

SwapChain::SwapChainSupportDetails SwapChain::querySwapChainSupport(const VkPhysicalDevice device,
                                                                    const VkSurfaceKHR surface) {
  SwapChain::SwapChainSupportDetails details;

  // Getting the surface capabilities
  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &details.capabilities);

  // Getting the format properties
  uint32_t formatCount;
  vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);
  if (formatCount != 0) {
    details.formats.resize(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, details.formats.data());
  }

  // Getting the present mode properties
  uint32_t presentModeCount;
  vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, nullptr);
  if (presentModeCount != 0) {
    details.presentModes.resize(presentModeCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount,
                                              details.presentModes.data());
  }

  return details;
}

SwapChain::SwapChain(const Device& device, const Window& window, const VkSwapchainKHR& oldSwapChain)
    : device(device), window(window) {
  // Querying the relevant swap chain properties of the physicalDevice
  SwapChainSupportDetails swapChainSupport =
      querySwapChainSupport(device.physicalDevice, window.surface);

  // Choosing the right properties for our application
  VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(swapChainSupport.formats);
  VkPresentModeKHR presentMode = chooseSwapPresentMode(swapChainSupport.presentModes);
  VkExtent2D extent = chooseSwapExtent(swapChainSupport.capabilities);

  // Setting the image size of the swap chain
  uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;
  // 0 is a special value for maxImageCount which means there is no maximum
  if (swapChainSupport.capabilities.maxImageCount > 0 &&
      imageCount > swapChainSupport.capabilities.maxImageCount)
    imageCount = swapChainSupport.capabilities.maxImageCount;

  // Create info for creating the swap chain
  VkSwapchainCreateInfoKHR createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  createInfo.surface = window.surface;
  createInfo.minImageCount = imageCount;
  createInfo.imageFormat = surfaceFormat.format;
  createInfo.imageColorSpace = surfaceFormat.colorSpace;
  createInfo.imageExtent = extent;

  // The imageArrayLayers specifies the amount of layers each image consists of. This is always 1
  // unless you are developing a stereoscopic 3D application. The imageUsage bit field specifies
  // what kind of operations we’ll use the images in the swap chain for. We’re going to directly
  // render to them, which means that they’re used as color attachment. It is also possible that
  // you’ll render images to a separate image first to perform operations like post-processing. In
  // that case you may use a value like VK_IMAGE_USAGE_TRANSFER_DST_BIT instead and use a memory
  // operation to transfer the rendered image to a swap chain image.
  createInfo.imageArrayLayers = 1;
  createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

  // we need to specify how to handle swap chain images that will be used across multiple queue
  // families. That will be the case in our application if the graphics queue family is different
  // from the presentation queue. We’ll be drawing on the images in the swap chain from the graphics
  // queue and then submitting them on the presentation queue. There are two ways to handle images
  // that are accessed from multiple queues:
  //
  // - VK_SHARING_MODE_EXCLUSIVE: An image is owned by one queue family at a time and ownership must
  // be explicitly transferred before using it in another queue family. This option offers the best
  // performance.
  // - VK_SHARING_MODE_CONCURRENT: Images can be used across multiple queue families without
  // explicit ownership transfers.
  //
  // If the queue families differ, then we’ll be using the concurrent mode in this tutorial to avoid
  // having to do the ownership chapters, because these involve some concepts that are better
  // explained at a later time. Concurrent mode requires you to specify in advance between which
  // queue families ownership will be shared using the queueFamilyIndexCount and pQueueFamilyIndices
  // parameters. If the graphics queue family and presentation queue family are the same, which will
  // be the case on most hardware, then we should stick to exclusive mode, because concurrent mode
  // requires you to specify at least two distinct queue families.
  QueueFamilyIndices indices = vps::findQueueFamilies(device.physicalDevice, window.surface);
  uint32_t queueFamilyIndices[] = {indices.graphicsAndComputeFamily.value(),
                                   indices.presentFamily.value()};
  if (indices.graphicsAndComputeFamily != indices.presentFamily) {
    createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
    createInfo.queueFamilyIndexCount = 2;
    createInfo.pQueueFamilyIndices = queueFamilyIndices;
  } else {
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.queueFamilyIndexCount = 0;      // Optional
    createInfo.pQueueFamilyIndices = nullptr;  // Optional
  }

  // We can specify that a certain transform should be applied to images in the swap chain if it is
  // supported (supportedTransforms in capabilities), like a 90 degree clockwise rotation or
  // horizontal flip. To specify that you do not want any transformation, simply specify the current
  // transformation.
  createInfo.preTransform = swapChainSupport.capabilities.currentTransform;

  // The compositeAlpha field specifies if the alpha channel should be used for blending with other
  // windows in the window system. You’ll almost always want to simply ignore the alpha channel,
  // hence VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR.
  createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;

  // The presentMode member speaks for itself. If the clipped member is set to VK_TRUE then that
  // means that we don’t care about the color of pixels that are obscured, for example because
  // another window is in front of them. Unless you really need to be able to read these pixels back
  // and get predictable results, you’ll get the best performance by enabling clipping.
  createInfo.presentMode = presentMode;
  createInfo.clipped = VK_TRUE;

  // With Vulkan it’s possible that your swap chain becomes invalid or unoptimized while your
  // application is running, for example because the window was resized. In that case the swap chain
  // actually needs to be recreated from scratch and a reference to the old one must be specified in
  // this field.
  createInfo.oldSwapchain = oldSwapChain;

  if (vkCreateSwapchainKHR(device.device, &createInfo, nullptr, &swapChain) != VK_SUCCESS)
    throw_exception("failed to create swap chain!");

  vkGetSwapchainImagesKHR(device.device, swapChain, &imageCount, nullptr);
  swapChainImages.resize(imageCount);
  vkGetSwapchainImagesKHR(device.device, swapChain, &imageCount, swapChainImages.data());

  swapChainImageFormat = surfaceFormat.format;
  swapChainExtent = extent;

  vps::createImageViews(device.device, swapChainImages, swapChainImageFormat,
                        VK_IMAGE_ASPECT_COLOR_BIT, 1, swapChainImageViews);
}

SwapChain::~SwapChain() {
  destroy();
}

void SwapChain::destroy() {
  if (device.device != nullptr) {
    for (auto& imageView : swapChainImageViews)
      vkDestroyImageView(device.device, imageView, nullptr);
    swapChainImageViews.clear();

    if (swapChain != nullptr) {
      vkDestroySwapchainKHR(device.device, swapChain, nullptr);
      swapChain = nullptr;
    }

    swapChainImages.clear();
  }
}

VkSurfaceFormatKHR SwapChain::chooseSwapSurfaceFormat(
    const std::vector<VkSurfaceFormatKHR>& formats) {
  for (const auto& availableFormat : formats) {
    // Our preferred format and colorSpace follow:
    if (availableFormat.format == VK_FORMAT_B8G8R8A8_SRGB &&
        availableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
      return availableFormat;
  }

  // If our preferred selection isn't available, just return the first format in `formats`
  return formats[0];
}

VkPresentModeKHR SwapChain::chooseSwapPresentMode(
    const std::vector<VkPresentModeKHR>& presentModes) {
  for (const auto& availablePresentMode : presentModes) {
    if (availablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR)
      return availablePresentMode;
  }

  return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D SwapChain::chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities) {
  // Vulkan tells us to match the resolution of the window by setting the width and height in the
  // `capabilities.currentExtent` member. However, some window managers do allow us to differ here
  // and this is indicated by setting the width and height in currentExtent to a special value: the
  // maximum value of uint32_t. In that case we’ll pick the resolution that best matches the window
  // within the `capabilities.minImageExtent` and `capabilities.maxImageExtent` bounds. But we must
  // specify the resolution in the correct unit.
  if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
    return capabilities.currentExtent;
  } else {
    // GLFW uses two units when measuring sizes: pixels and screen coordinates. For example, the
    // resolution {WIDTH, HEIGHT} that we specified earlier when creating the window is measured in
    // screen coordinates. But Vulkan works with pixels, so the swap chain extent must be specified
    // in pixels as well. Unfortunately, if you are using a high DPI display (like Apple’s Retina
    // display), screen coordinates don’t correspond to pixels. Instead, due to the higher pixel
    // density, the resolution of the window in pixel will be larger than the resolution in screen
    // coordinates. So if Vulkan doesn’t fix the swap extent for us, we can’t just use the original
    // {WIDTH, HEIGHT}. Instead, we must use glfwGetFramebufferSize to query the resolution of the
    // window in pixel before matching it against the minimum and maximum image extent.
    int width, height;
    glfwGetFramebufferSize((GLFWwindow*)window.window, &width, &height);
    VkExtent2D actualExtent = {(uint32_t)(width), (uint32_t)(height)};

    // `clamps` documentation: If the value of v is within [lo, hi], returns v; otherwise returns
    // the nearest boundary.
    actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width,
                                    capabilities.maxImageExtent.width);
    actualExtent.height = std::clamp(actualExtent.height, capabilities.minImageExtent.height,
                                     capabilities.maxImageExtent.height);

    return actualExtent;
  }
}
