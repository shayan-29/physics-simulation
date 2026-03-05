#include "helpers/extensions.hpp"

#include <cstring>

#ifdef NDEBUG
static const bool debugMode = false;
#else
static const bool debugMode = true;
#endif

std::vector<const char*> vps::getRequiredExtensions() {
  // Stoes the number of extensions that GLFW needs
  uint32_t glfwExtensionCount = 0;

  // An array of strings containg the names of the extensions that GLFW needs
  const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

  // Initializing a vector from glfwExtensions
  std::vector<const char*> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);

  // VK_EXT_DEBUG_UTILS_EXTENSION_NAME macro is equal to the literal string
  // "VK_EXT_debug_utils" and should only be required if we're in debug mode
  // (i.e., enableValdiationLayers is true)
  if (debugMode)
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

  extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
  return extensions;
}

std::vector<VkExtensionProperties> vps::getSupportedExtensions() {
  // Retrieving the number of extensions that Vulkan supports
  uint32_t extensionCount = 0;
  vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);

  // Retreiving the info regarding the supported extensions and storing it in
  // a vector
  std::vector<VkExtensionProperties> extensions(extensionCount);
  vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, extensions.data());

  return extensions;
}

const std::vector<const char*> vps::checkExtenionsSupport(
    const std::vector<const char*>& extensions) {
  std::vector<const char*> unsupportedExtensions;

  // Checking if Vulkan supports all of GLFW's required extensions
  auto supportedExtensions = vps::getSupportedExtensions();
  for (size_t i = 0; i < extensions.size(); i++) {
    bool isSupported = false;
    const char* extension = extensions[i];
    for (const auto& supportedExtension : supportedExtensions) {
      if (strcmp(supportedExtension.extensionName, extension) == 0) {
        isSupported = true;
        break;
      }
    }

    if (!isSupported)
      unsupportedExtensions.push_back(extension);
  }

  return unsupportedExtensions;
}
