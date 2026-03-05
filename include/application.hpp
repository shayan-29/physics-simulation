#pragma once
#ifndef APPLICATION
#define APPLICATION

#include <memory>
#include <vector>

#include "command-buffers.hpp"
#include "command-pool.hpp"
#include "debug-messenger.hpp"
#include "descriptor-pool.hpp"
#include "descriptor-sets.hpp"
#include "device.hpp"
#include "graphics/base-graphics-pipeline.hpp"
#include "graphics/camera.hpp"
#include "graphics/sphere.hpp"
#include "graphics/swap-chain.hpp"
#include "helpers/extensions.hpp"
#include "helpers/queue-family.hpp"
#include "instance.hpp"
#include "model.hpp"
#include "physics/compute-pipeline.hpp"
#include "window.hpp"

const uint32_t MAX_FRAMES_IN_FLIGHT = 2;

class Application {
 public:
  Application();

  void run();
  void destroy();

 private:
  Window window;
  Device device;
  std::unique_ptr<SwapChain> swapChain;
  Camera camera;
  CommandPool graphicsAndComputeCommandPool;
  CommandBuffers computeCommandBuffers;
  DescriptorSetLayout computeDescriptorSetLayout;
  std::vector<std::unique_ptr<Model>> models;
  ComputePipeline computePipeline;
  DescriptorPool computeDescriptorPool;
  DescriptorSets computeDescriptorSets;

  // Keeps track of the current frame
  uint32_t currentFrame = 0;

  // signal that an image has been acquired from the swapchain and is ready for rendering
  std::vector<VkSemaphore> imageAvailableSemaphores;

  // signal that rendering has finished and presentation can happen
  std::vector<VkSemaphore> renderFinishedSemaphores;

  // a fence to make sure only one frame is rendering at a time
  std::vector<VkFence> graphicsInFlightFences;

  std::vector<VkFence> computeInFlightFences;
  std::vector<VkSemaphore> computeFinishedSemaphores;

  std::chrono::high_resolution_clock::time_point frameStartTime =
      std::chrono::high_resolution_clock::now();

  // Flag used to indicate that the frame buffer has been resized
  bool framebufferResized = false;

  uint32_t fps = 0;
  float fpsTimer = 0.0;

  /** Helper function to recreate the swap chain and the other properties that depend on it */
  void recreateSwapChain();

  /**
   * @brief
   * At a high level, rendering a frame in Vulkan consists of a common set of steps:
   * - Wait for the previous frame to finish
   * - Acquire an image from the swap chain
   * - Record a command buffer which draws the scene onto that image
   * - Submit the recorded command buffer
   * - Present the swap chain image
   *
   * In Vulkan, we have to explicitly synchronize work that is asynchronous. This involves typical
   * synchronization techniques such as semaphores. More on synchronization in vulkan can be found
   * [here](https://docs.vulkan.org/tutorial/latest/03_Drawing_a_triangle/03_Drawing/02_Rendering_and_presentation.html#_synchronization)
   */
  void drawFrame(float dt);

  /**
   * @brief Callback that is ran when the window has been resized
   *
   * @param window Reference to the window that has been resized
   * @param width The new width of the window
   * @param height The new height of the window
   */
  static void framebufferResizeCallback(GLFWwindow* window, int width, int height);

  /**
   * @brief Callback that is ran when the user scrolls on their scroll wheel or touchpad
   *
   * @param window Reference to the window that has been resized
   * @param xOffset Scroll offset in the "horizontal" direction. Should be 0 if using a mouse
   * @param yOffset Scroll offset in the "vertical" direction. If using a mouse, should be 1 when
   * scrolling from down to up and -1 when scrolling from up to down
   */
  static void scrollCallback(GLFWwindow* window, double xOffset, double yOffset);
};
#endif