#pragma once
#ifndef GRAPHICS_HELPERS_EXTENSIONS_H
#define GRAPHICS_HELPERS_EXTENSIONS_H

#include <GLFW/glfw3.h>
#include <vulkan/vulkan_core.h>
#include <vector>

namespace vps {
/** Returns a vector representing the names of the extensions that are required for this application
 */
std::vector<const char*> getRequiredExtensions();

/**
 * @brief Get the extensions that vulkan supports
 *
 * @return std::vector<VkExtensionProperties>
 */
std::vector<VkExtensionProperties> getSupportedExtensions();

/**
 * Checks if vulkan supports the given extensions
 *
 * @param[out] extensions The name of the extensions to check
 * @return A vector of strings that represent the extensions that aren't
 * supported. If all extensions are supported then this vector is empty
 */
const std::vector<const char*> checkExtenionsSupport(const std::vector<const char*>& extensions);
}  // namespace vps

#endif
