#include "instance.hpp"

#include <cstring>
#include <string>

#include "debug-messenger.hpp"
#include "helpers/extensions.hpp"
#include "utils/exception.hpp"

// The NDEBUG macro is part of the C++ standard and means "not debug"
#ifdef NDEBUG
static const bool enableValidationLayers = false;
#else
static const bool enableValidationLayers = true;
#endif

/** @brief The vulkan instance for this app */
static VkInstance instance;

void vps::createInstance() {
  // Stores an array of the validation layers that the app needs but the vulkan instance does not
  // support
  std::vector<std::string> unsupportedLayers;

  // Retireiving all the validation layers that vulkan supports
  uint32_t layerCount;
  vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
  std::vector<VkLayerProperties> supportedLayers(layerCount);
  vkEnumerateInstanceLayerProperties(&layerCount, supportedLayers.data());

  // Checking if Vulkan supports the specified validation layers
  for (const auto& validationLayer : VALIDATION_LAYERS) {
    bool isSupported = false;
    for (const auto& supportedLayer : supportedLayers) {
      if (strcmp(supportedLayer.layerName, validationLayer) == 0) {
        isSupported = true;
        break;
      }
    }

    if (!isSupported)
      unsupportedLayers.push_back(validationLayer);
  }

  // Throwing an error if vulkan doesn't support the required validation layers
  if (enableValidationLayers && unsupportedLayers.size() != 0) {
    std::string errMsg = "Vulkan doesn't support the following validation layers: ";
    for (const auto& layer : unsupportedLayers)
      errMsg = strcat(errMsg.data(), layer.data());
    throw_exception(errMsg);
  }

  // Checking if Vulkan supports the required extensions
  auto extensions = vps::getRequiredExtensions();
  auto unsupportedExts = vps::checkExtenionsSupport(extensions);

  // Throwing an error if vulkan doesn't support the required extensions
  if (unsupportedExts.size() != 0) {
    std::string errMsg = "Vulkan doesn't support the following extension: ";
    for (const auto& ext : unsupportedExts)
      errMsg = strcat(errMsg.data(), ext);
    throw_exception(errMsg);
  }

  // We’ll first have to fill in a struct with some information about our application. This struct
  // is called VkApplicationInfo, which in particular is optional but may be useful for optimization
  VkApplicationInfo appInfo{};

  // structs in Vulkan require you to explicitly specify the type in the sType member
  appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;

  // Specifying other members
  appInfo.pApplicationName = "Physics Simulation";
  appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
  appInfo.pEngineName = "Physics Engine";
  appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
  appInfo.apiVersion = VK_API_VERSION_1_3;

  // This next struct is not optional and tells the Vulkan driver which global extensions and
  // validation layers we want to use. Global here means that they apply to the entire program and
  // not a specific device.
  VkInstanceCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  createInfo.pApplicationInfo = &appInfo;

  // Passing in the GLFW extensions
  createInfo.enabledExtensionCount = (uint32_t)(extensions.size());
  createInfo.ppEnabledExtensionNames = extensions.data();

  // NOTE: Objects are automatically deallocated when they go out of scope. Since a pointer to
  // `debugCreateInfo`is going to be passed to a `createInfo` property, we must make sure this
  // variable does not get deallocated before the `vkCreateInstance` call. To ensure this, we
  // initialize our object here, outside the scope of the if-else statement.
  VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};
  if (enableValidationLayers) {
    // We're currently in debug mode, so...
    // Passing in the validation layers
    createInfo.enabledLayerCount = (uint32_t)(VALIDATION_LAYERS.size());
    createInfo.ppEnabledLayerNames = VALIDATION_LAYERS.data();

    // In order to debug any issues caused by the `vkCreateInstance` and
    // `vkDestroyInstance` calls, we need to pass a createInfo that is
    // responsible for debugging and pass it to pNext. More on this can be
    // found
    // [here](https://docs.vulkan.org/tutorial/latest/03_Drawing_a_triangle/00_Setup/02_Validation_layers.html#_debugging_instance_creation_and_destruction)
    vpsDebugMessenger::populateCreateInfo(debugCreateInfo);
    createInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT*)&debugCreateInfo;
  } else {
    // We're currently not in debug mode, so...
    createInfo.enabledLayerCount = 0;
    createInfo.pNext = nullptr;
  }

  createInfo.flags = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;

  if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS)
    throw_exception("failed to create instance!");
}

const VkInstance vps::getInstance() {
  return instance;
}

void vps::destroyInstance() {
  if (instance == nullptr)
    return;

  vkDestroyInstance(instance, nullptr);
  instance = nullptr;
}
