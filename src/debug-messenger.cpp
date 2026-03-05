#include "debug-messenger.hpp"

#include <iostream>

#include "instance.hpp"
#include "utils/exception.hpp"

#ifdef NDEBUG
static const bool debugMode = false;
#else
static const bool debugMode = true;
#endif

/** Handle that is used to manage the debug callback (in this case, the method `debugCallback`)
 * and pass it to Vulkan */
static VkDebugUtilsMessengerEXT debugMessenger;

/**
 * @brief An explicit callback specifying how to handle any debug messages
 * produced by Vulkan.
 *
 * The validation layers will print debug messages to the standard output by
 * default, but we can also handle them ourselves by providing an explicit
 * callback in our program.
 *
 * In order to utilize this callback mechanism, you need to pass in the
 * `VK_EXT_DEBUG_UTILS_EXTENSION_NAME` extension to the vkInstance
 *
 * The `VKAPI_ATTR` and `VKAPI_CALL` in the function definition ensure that
 * the function has the right signature for Vulkan to call it.
 *
 * The callback returns a boolean that indicates if the Vulkan call that
 * triggered the validation layer message should be aborted. If the callback
 * returns true, then the call is aborted with the
 * `VK_ERROR_VALIDATION_FAILED_EXT` error. This is normally only used to test
 * the validation layers themselves, so you should always return `VK_FALSE`.
 *
 * Check this
 * [source](https://docs.vulkan.org/tutorial/latest/03_Drawing_a_triangle/00_Setup/02_Validation_layers.html#_message_callback)
 * to find out more about this function and what each parameter represents
 * along with their possible values
 */
static VKAPI_ATTR VkBool32 VKAPI_CALL
debugCallback(const VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
              const VkDebugUtilsMessageTypeFlagsEXT messageType,
              const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
              void* pUserData) {
  std::cerr << "validation layer: " << pCallbackData->pMessage << std::endl;

  return VK_FALSE;
}

/**
 * In order to attach our *debug messenger* to a Vulkan instance, we need to
 * invoke the `vkCreateDebugUtilsMessengerEXT` function, which creates a
 * `VkDebugUtilsMessengerEXT` object. However, since  this function is an
 * extension function, it is not automatically loaded, so we have to look up
 * its address ourselves using `vkGetInstanceProcAddr`. We do this via this
 * proxy function and then invoke the function accordingly.
 */
static VkResult createDebugUtilsMessengerEXT(const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
                                             const VkAllocationCallbacks* pAllocator,
                                             VkDebugUtilsMessengerEXT* pDebugMessenger) {
  // Fetching the address of vkCreateDebugUtilsMessengerEXT
  auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
      vps::getInstance(), "vkCreateDebugUtilsMessengerEXT");
  // Invoking the function if it was successfully received
  if (func != nullptr)
    return func(vps::getInstance(), pCreateInfo, pAllocator, pDebugMessenger);
  else
    return VK_ERROR_EXTENSION_NOT_PRESENT;
};

static void destroyDebugUtilsMessengerEXT(VkDebugUtilsMessengerEXT debugMessenger,
                                          const VkAllocationCallbacks* pAllocator) {
  auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
      vps::getInstance(), "vkDestroyDebugUtilsMessengerEXT");
  if (func != nullptr) {
    func(vps::getInstance(), debugMessenger, pAllocator);
  }
}

void vpsDebugMessenger::create() {
  if (!debugMode)
    return;

  VkDebugUtilsMessengerCreateInfoEXT createInfo;
  vpsDebugMessenger::populateCreateInfo(createInfo);

  if (createDebugUtilsMessengerEXT(&createInfo, nullptr, &debugMessenger) != VK_SUCCESS)
    throw_exception("failed to set up debug messenger!");
}

void vpsDebugMessenger::destroy() {
  if (!debugMode || debugMessenger == nullptr)
    return;
  destroyDebugUtilsMessengerEXT(debugMessenger, nullptr);
  debugMessenger = nullptr;
}

void vpsDebugMessenger::populateCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo) {
  createInfo = {};
  createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;

  // Specify the types of severity you want the callback to be triggered for.
  // I've excluded `VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT` for this
  // handler
  createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;

  // Filter which types of messages your callback is notified about. I’ve
  // simply enabled all types here.
  createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;

  createInfo.pfnUserCallback = debugCallback;  // Pointer to the callback function

  // You can optionally pass a pointer to the pUserData field which will be
  // passed along to the callback function via the `pUserData` parameter. You
  // could use this to pass a pointer to the Application class,
  // for example.
  createInfo.pUserData = nullptr;
}
