#include "physics/compute-pipeline.hpp"

#include <regex>

#include "helpers/one-time-command-buffer.hpp"
#include "utils/exception.hpp"
#include "utils/file.hpp"
#include "utils/math.hpp"
#include "utils/memory.hpp"

ComputePipeline::ComputePipeline(const Device& device,
                                 const CommandPool& commandPool,
                                 const DescriptorSetLayout& computeDescriptorSetLayout,
                                 uint32_t framesInFlight)
    : device(device) {
  VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
  pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  pipelineLayoutInfo.setLayoutCount = 1;
  pipelineLayoutInfo.pSetLayouts = &computeDescriptorSetLayout.descriptorSetLayout;

  if (vkCreatePipelineLayout(device.device, &pipelineLayoutInfo, nullptr, &pipelineLayout) !=
      VK_SUCCESS)
    throw_exception("failed to create compute pipeline layout!");

  // Reading in the compute shader code
  auto compShaderPath = vps::findPaths(vps::ASSETS_DIR, std::regex(".+\\.comp.spv"))[0];
  auto compShaderCode = vps::readFile(compShaderPath);
  VkShaderModule compShaderModule = vps::createShaderModule(device, compShaderCode);
  compShaderCode.clear();

  VkPipelineShaderStageCreateInfo computeShaderStageInfo{};
  computeShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  computeShaderStageInfo.stage = VK_SHADER_STAGE_COMPUTE_BIT;
  computeShaderStageInfo.module = compShaderModule;
  computeShaderStageInfo.pName = "main";

  VkComputePipelineCreateInfo pipelineInfo{};
  pipelineInfo.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
  pipelineInfo.layout = pipelineLayout;
  pipelineInfo.stage = computeShaderStageInfo;

  if (vkCreateComputePipelines(device.device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr,
                               &computePipeline) != VK_SUCCESS)
    throw_exception("failed to create compute pipeline!");

  vkDestroyShaderModule(device.device, compShaderModule, nullptr);

  VkDeviceSize particlesSize = sizeof(Particle) * PARTICLE_COUNT;

  // Creating the staging buffer to temporarily store the initial particle data
  VkBuffer stagingBuffer;
  VmaAllocation stagingBufferAllocation;
  vps::createBuffer(device.allocator, particlesSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                    stagingBuffer, stagingBufferAllocation,
                    VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT);
  vmaCopyMemoryToAllocation(device.allocator, particles.data(), stagingBufferAllocation, 0,
                            (VkDeviceSize)particlesSize);

  // Getting min alignment properties for our buffer data
  VkPhysicalDeviceProperties deviceProperties;
  vkGetPhysicalDeviceProperties(device.physicalDevice, &deviceProperties);
  VkDeviceSize minUboOffsetAlignment = deviceProperties.limits.minUniformBufferOffsetAlignment;
  VkDeviceSize minStorageOffsetAlignment = deviceProperties.limits.minStorageBufferOffsetAlignment;

  // Storing the offsets for where our data will be allocated
  for (size_t i = 0; i < framesInFlight; i++) {
    // Determining the byte offset of ssbo as the offset where the previous buffer ended
    VkDeviceSize ssboOffset;
    if (i == 0)
      ssboOffset = 0;
    else
      ssboOffset = vps::roundToNextNearestMultiple(
          computeUboOffsets.at(i - 1) + sizeof(ComputeUniformBufferObject),
          minStorageOffsetAlignment);

    shaderStorageOffsets.push_back(ssboOffset);
    computeUboOffsets.push_back(
        vps::roundToNextNearestMultiple(ssboOffset + particlesSize, minUboOffsetAlignment));
  }

  // We must update the buffer size of the GPU's buffer to accomodate the UBOs
  VkDeviceSize gpuBufferSize =
      computeUboOffsets.at(framesInFlight - 1) + sizeof(ComputeUniformBufferObject);

  // Creating the GPU buffer for the compute shader's storage
  vps::createBuffer(device.allocator, gpuBufferSize * framesInFlight,
                    VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
                        VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                    buffer, allocation,
                    VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                        VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT |
                        VMA_ALLOCATION_CREATE_MAPPED_BIT);

  // Copying the shader storage buffer data from the staging buffer into the GPU's
  // buffer
  OneTimeCommandBuffer(device, commandPool, [=](VkCommandBuffer& commandBuffer) {
    for (size_t i = 0; i < framesInFlight; i++) {
      vps::copyBuffer(commandBuffer, stagingBuffer, buffer, particlesSize, 0,
                      shaderStorageOffsets[i]);
    }
  });
  vmaDestroyBuffer(device.allocator, stagingBuffer, stagingBufferAllocation);
}

ComputePipeline::~ComputePipeline() {
  destroy();
}

// ComputePipeline::ComputePipeline(const ComputePipeline& other) : device(other.device) {
//   *this = other;
// }

// ComputePipeline& ComputePipeline::operator=(const ComputePipeline& other) {
//   if (this != &other) {
//     buffer = other.buffer;
//     allocation = other.allocation;
//     pipelineLayout = other.pipelineLayout;
//     computePipeline = other.computePipeline;
//   }
//   return *this;
// }

void ComputePipeline::destroy() {
  if (device.device != nullptr && device.allocator != nullptr) {
    if (buffer != nullptr && allocation != nullptr) {
      vmaDestroyBuffer(device.allocator, buffer, allocation);
      buffer = nullptr;
      allocation = nullptr;
    }

    if (computePipeline != nullptr) {
      vkDestroyPipeline(device.device, computePipeline, nullptr);
      computePipeline = nullptr;
    }

    if (pipelineLayout != nullptr) {
      vkDestroyPipelineLayout(device.device, pipelineLayout, nullptr);
      pipelineLayout = nullptr;
    }
  }
}