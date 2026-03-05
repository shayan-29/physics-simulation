#pragma once
#ifndef PHYSICS_COMPUTE_PIPELINE_HPP
#define PHYSICS_COMPUTE_PIPELINE_HPP

#include <vulkan/vulkan_core.h>
#include <vector>

#include "VmaUsage.hpp"
#include "command-pool.hpp"
#include "descriptor-set-layout.hpp"
#include "device.hpp"
#include "physics/particle.hpp"

#include "window.hpp"

/**
 * @brief The descriptor that we'll use to allow the compute shader access the buffer that contains
 * delta time data.
 *
 * A uniform object in GLSL is one that doesn't change too frequently. For a single render pass,
 * the vertex shader program may be ran multiple times (e.g., at least once for each vertex) but
 * since the buffer storing the transformation matrices isn't going to change in the shader program
 * for a single frame/image, we store it as a uniform object
 *
 * For more on descriptors, checkout this [introudction
 * section](https://docs.vulkan.org/tutorial/latest/05_Uniform_buffers/00_Descriptor_set_layout_and_buffer.html#_introduction)
 */
struct ComputeUniformBufferObject {
  float deltaTime = 1.0f;
};

class ComputePipeline {
 public:
  VkBuffer buffer;
  VmaAllocation allocation;

  std::vector<VkDeviceSize> shaderStorageOffsets;

  std::vector<VkDeviceSize> computeUboOffsets;

  std::vector<Particle> particles = Particle::generateRandomParticles(WIDTH, HEIGHT);

  VkPipelineLayout pipelineLayout;
  VkPipeline computePipeline;

  ComputePipeline(const Device& device,
                  const CommandPool& commandPool,
                  const DescriptorSetLayout& computeDescriptorSetLayout,
                  uint32_t framesInFlight);
  ~ComputePipeline();

  void destroy();

 protected:
  const Device& device;
};

#endif
