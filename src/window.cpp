#include "window.hpp"

#include "instance.hpp"
#include "utils/exception.hpp"

Window::Window() {
  // The first three parameters specify the width, height and title of the window. The fourth
  // parameter allows you to optionally specify a monitor to open the window on and the last
  // parameter is only relevant to OpenGL.
  window = glfwCreateWindow(WIDTH, HEIGHT, "Physics", nullptr, nullptr);

  VkResult res = glfwCreateWindowSurface(vps::getInstance(), window, nullptr, &surface);
  if (res != VK_SUCCESS)
    throw_exception("failed to create window surface!");
}

Window::~Window() {
  destroy();
}

// Window::Window(const Window& other) {
//   *this = other;
// }

// Window& Window::operator=(const Window& other) {
//   if (this != &other) {
//     window = other.window;
//     surface = other.surface;
//   }
//   return *this;
// }

void Window::destroy() {
  auto instance = vps::getInstance();
  if (instance != nullptr) {
    if (surface != nullptr) {
      vkDestroySurfaceKHR(instance, surface, nullptr);
      surface = nullptr;
    }

    if (window != nullptr) {
      glfwDestroyWindow(window);
      window = nullptr;
    }
  }
}
