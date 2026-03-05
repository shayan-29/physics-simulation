#pragma once
#ifndef GRAPHICS_SWAP_CHAIN_H
#define GRAPHICS_SWAP_CHAIN_H

#include <GLFW/glfw3.h>
#include <vulkan/vulkan_core.h>
#include <vector>

#include "device.hpp"
#include "window.hpp"

class SwapChain {
 public:
  /**
   * There are 3 types of properties we need to check for the swap chain:
   * - Basic surface capabilities (min/max number of images in swap chain, min/max width and height
   * of images)
   * - Surface formats (pixel format, color space)
   * - Available presentation modes
   */
  struct SwapChainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities;
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> presentModes;
  };

  VkSwapchainKHR swapChain;

  /* Contains the images in the swap chain */
  std::vector<VkImage> swapChainImages;

  /**
   * @brief Stores the image views of the images in the swap chain
   *
   * To use any VkImage, including those in the swap chain, in the render pipeline we have to create
   * a VkImageView object. An image view is quite literally a view into an image. It describes how
   * to access the image and which part of the image to access, for example if it should be treated
   * as a 2D texture depth texture without any mipmapping levels.
   */
  std::vector<VkImageView> swapChainImageViews;

  /** The desired swap chain format we're targetting for this application */
  VkFormat swapChainImageFormat;

  /* The desired swap chain extent we're targetting for this application */
  VkExtent2D swapChainExtent;

  /**
   * @brief Construct a new Swap Chain object
   *
   * Vulkan does not have the concept of a "default framebuffer", hence it requires an
   * infrastructure that will own the buffers we will render to before we visualize them on the
   * screen.  This infrastructure is known as the swap chain and must be created explicitly in
   * Vulkan. The swap chain is essentially a queue of images that are waiting to be presented to the
   * screen. Our application will acquire such an image to draw to it, and then return it to the
   * queue. Swap chains are presented in vulkan as device extensions and not instance extensions
   * (i.e., global extensions) because some devices may not be capable of presenting images to a
   * screen
   *
   * @param device An instance of the `Device` class
   * @param surface The abstract surface that is used to represent the actual surface to render to
   * @param window The actual surface to render to (in this case, a GLFW window)
   * @param oldSwapChain (optional) The old swap chain that has become invalid which this new swap
   * chain will replace
   */
  SwapChain(const Device& device,
            const Window& window,
            const VkSwapchainKHR& oldSwapChain = VK_NULL_HANDLE);
  ~SwapChain();

  void destroy();

  /**
   * @brief Queries the relevant swap chain properties from the given device
   *
   * @param device The physical device that supports swap chain
   * @param surface The abstract representation of a surface that Vulkan will render images to
   * @return SwapChainSupportDetails
   */
  static SwapChainSupportDetails querySwapChainSupport(const VkPhysicalDevice device,
                                                       const VkSurfaceKHR surface);

 private:
  const Device& device;
  const Window& window;

  /**
   * @brief Chooses the best swap surface format from the given set of formats.
   *
   * @param formats The given set of formats to choose from. Each `VkSurfaceFormatKHR` entry
   * contains a format and a colorSpace member. The format member specifies the color channels and
   * types. For example, `VK_FORMAT_B8G8R8A8_SRGB` means that we store the B, G, R and alpha
   * channels in that order with  an 8 bit unsigned integer for a total of 32 bits per pixel. The
   * colorSpace member indicates if the sRGB color space is supported or not using the
   * `VK_COLOR_SPACE_SRGB_NONLINEAR_KHR` flag.
   * @return VkSurfaceFormatKHR
   */
  VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats);

  /**
   * @brief Chooses the best presentation mode option from the given set of presentation modes
   *
   * The presentation mode is arguably the most important setting for the swap chain, because it
   * represents the actual conditions for showing images to the screen. There are four possible
   * modes available in Vulkan:
   *
   * - `VK_PRESENT_MODE_IMMEDIATE_KHR`: Images submitted by your application are transferred to the
   * screen right away, which may result in tearing. This is equivalent to unlocking your framerate.
   *
   * - `VK_PRESENT_MODE_FIFO_KHR`: The swap chain is a queue where the display takes an image from
   * the front of the queue when the display is refreshed and the program inserts rendered images at
   * the back of the queue. If the queue is full then the program has to wait. This is most similar
   * to vertical sync as found in modern games. The moment that the display is refreshed is known as
   * "vertical blank".
   *
   * - `VK_PRESENT_MODE_FIFO_RELAXED_KHR`: This mode only differs from the previous one if the
   * application is late and the queue was empty at the last vertical blank. Instead of waiting for
   * the next vertical blank, the image is transferred right away when it finally arrives. This may
   * result in visible tearing.
   *
   * - `VK_PRESENT_MODE_MAILBOX_KHR`: This is another variation of the second mode. Instead of
   * blocking the application when the queue is full, the images that are already queued are simply
   * replaced with the newer ones. This mode can be used to render frames as fast as possible while
   * still avoiding tearing, resulting in fewer latency issues than standard vertical sync. This is
   * commonly known as "triple buffering", although the existence of three buffers alone does not
   * necessarily mean that the framerate is unlocked.
   *
   * @param availablePresentModes
   * @return VkPresentModeKHR
   */
  VkPresentModeKHR chooseSwapPresentMode(
      const std::vector<VkPresentModeKHR>& availablePresentModes);

  /**
   * @brief The swap extent is the resolution of the swap chain images and it’s almost always
   * exactly equal to the resolution of the window that we’re drawing to in pixels. The range of the
   * possible resolutions is defined in the VkSurfaceCapabilitiesKHR structure.
   *
   * @param capabilities
   * @return VkExtent2D
   */
  VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities);
};

#endif