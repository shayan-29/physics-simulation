#ifndef INSTANCE_HPP
#define INSTANCE_HPP

#include <vulkan/vulkan_core.h>
#include <cstring>
#include <vector>

#include "debug-messenger.hpp"
#include "helpers/extensions.hpp"
#include "utils/exception.hpp"

/**
 * Validation layers are optional components that hook into Vulkan function calls to apply
 * additional operations. These are useful for debugging since they add a layer on top of all your
 * vulkan calls to apply certain operations or checks. Examples include:
 *
 * * Checking the values of parameters against the specification to detect
 * misuse
 * * Tracking creation and destruction of objects to find resource leaks
 * * Checking thread safety by tracking the threads that calls originate from
 * * Logging every call and its parameters to the standard output
 * * Tracing Vulkan calls for profiling and replaying
 *
 * The VK_LAYER_KHRONOS_validation layer is provided by the Vulkan SDK and
 * offers a good suite of common operations
 */
const std::vector<const char*> VALIDATION_LAYERS = {"VK_LAYER_KHRONOS_validation"};

namespace vps {
extern void createInstance();

/** @brief Returns the vulkan instance for this app (lazily initializes) */
extern const VkInstance getInstance();

extern void destroyInstance();
}  // namespace vps

#endif
