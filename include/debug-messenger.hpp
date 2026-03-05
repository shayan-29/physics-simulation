#pragma once
#ifndef DEBUG_MESSENGER_H
#define DEBUG_MESSENGER_H

#include <vulkan/vulkan_core.h>

namespace vpsDebugMessenger {
extern void create();

extern void destroy();

extern void populateCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);
};  // namespace vpsDebugMessenger

#endif
