#pragma once
#ifndef WINDOW_HPP
#define WINDOW_HPP

#include <vulkan/vulkan_core.h>

#include <GLFW/glfw3.h>  // NOTE: Always include GLFW AFTER you include vulkan_core, or else you'll get a compiler error

const uint32_t WIDTH = 800;
const uint32_t HEIGHT = 600;

class Window {
 public:
  GLFWwindow* window;

  /**
   * Represents an abstract type of surface to present rendered images to.  The reason we have this
   * is because Vulkan is platform agnostic, so it needs a consistent way to interact with different
   * windows regardless of the window-type. The surface in our program will be backed by the window
   * that we’ve already opened with GLFW.  */
  VkSurfaceKHR surface;

  Window();
  ~Window();

  void destroy();
};

#endif
