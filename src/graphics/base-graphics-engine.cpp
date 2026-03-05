#include "graphics/base-graphics-engine.hpp"

#include "command-buffers.hpp"
#include "descriptor-pool.hpp"
#include "descriptor-set-layout.hpp"
#include "descriptor-sets.hpp"
#include "graphics/base-graphics-pipeline.hpp"
#include "graphics/base-render-pass.hpp"
#include "graphics/framebuffers.hpp"
#include "graphics/image-attachment.hpp"
#include "utils/exception.hpp"
#include "utils/image.hpp"

static std::unique_ptr<CommandBuffers> commandBuffers;
static std::unique_ptr<DescriptorSetLayout> descriptorSetLayout;
static std::unique_ptr<DescriptorPool> descriptorPool;
static std::vector<std::unique_ptr<DescriptorSets>> descriptorSetsList;
static std::unique_ptr<ImageAttachment> colorImage;
static std::unique_ptr<ImageAttachment> depthImage;
static std::unique_ptr<Framebuffers> framebuffers;

static std::unique_ptr<const Device> device;
static std::unique_ptr<const SwapChain> swapChain;

void vpsBaseGraphicsEngine::create(const Device& device_p,
                                   const SwapChain& swapChain_p,
                                   const CommandPool& commandPool,
                                   const std::vector<std::unique_ptr<Model>>& models,
                                   uint32_t numOfFrames) {
  device = std::make_unique<const Device>(device_p);
  swapChain = std::make_unique<const SwapChain>(swapChain_p);

  commandBuffers = std::make_unique<CommandBuffers>(*device, commandPool, numOfFrames);
  descriptorSetLayout = std::make_unique<DescriptorSetLayout>(
      *device, []() -> std::vector<VkDescriptorSetLayoutBinding> {
        VkDescriptorSetLayoutBinding uboLayoutBinding{};
        uboLayoutBinding.binding = 0;
        uboLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        uboLayoutBinding.descriptorCount = 1;
        uboLayoutBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        VkDescriptorSetLayoutBinding samplerLayoutBinding{};
        samplerLayoutBinding.binding = 1;
        samplerLayoutBinding.descriptorCount = 1;
        samplerLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        samplerLayoutBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        std::vector<VkDescriptorSetLayoutBinding> bindings = {uboLayoutBinding,
                                                              samplerLayoutBinding};
        return bindings;
      });
  descriptorPool = std::make_unique<DescriptorPool>(
      device->device, numOfFrames * models.size(), [=]() -> std::vector<VkDescriptorPoolSize> {
        std::vector<VkDescriptorPoolSize> poolSizes{};
        poolSizes.resize(2);
        poolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        poolSizes[0].descriptorCount = numOfFrames;
        poolSizes[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSizes[1].descriptorCount = numOfFrames;
        return poolSizes;
      });

  vps::createBaseRenderPass(*device, *swapChain);
  vpsBaseGraphicsPipeline::create(*device, commandPool, *descriptorSetLayout, models, numOfFrames);

  for (const auto& model : models)
    descriptorSetsList.push_back(std::make_unique<DescriptorSets>(
        *device, *descriptorPool, *descriptorSetLayout, numOfFrames,
        [&](uint32_t i, const VkDescriptorSet& descriptorSet) {
          std::vector<VkWriteDescriptorSet> descriptorWrites{};
          descriptorWrites.resize(2);

          descriptorWrites[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
          descriptorWrites[0].dstSet = descriptorSet;
          descriptorWrites[0].dstBinding = 0;
          descriptorWrites[0].dstArrayElement = 0;

          // We need to specify the type of descriptor again. It’s possible to update multiple
          // descriptors at once in an array, starting at index dstArrayElement. The
          // descriptorCount field specifies how many array elements you want to update. The last
          // field references an array with descriptorCount structs that actually configure the
          // descriptors. It depends on the type of descriptor which one of the three you actually
          // need to use. The pBufferInfo field is used for descriptors that refer to buffer data,
          // pImageInfo is used for descriptors that refer to image data, and pTexelBufferView is
          // used for descriptors that refer to buffer views. Our descriptor is based on buffers,
          // so we’re using pBufferInfo.
          descriptorWrites[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
          descriptorWrites[0].descriptorCount = 1;

          VkDescriptorBufferInfo bufferInfo{};
          bufferInfo.buffer = vpsBaseGraphicsPipeline::get().buffer;
          bufferInfo.offset = vpsBaseGraphicsPipeline::get().graphicsUboOffsets[i];
          bufferInfo.range = sizeof(GraphicsUniformBufferObject);
          descriptorWrites[0].pBufferInfo = &bufferInfo;

          descriptorWrites[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
          descriptorWrites[1].dstSet = descriptorSet;
          descriptorWrites[1].dstBinding = 1;
          descriptorWrites[1].dstArrayElement = 0;
          descriptorWrites[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
          descriptorWrites[1].descriptorCount = 1;

          auto imageInfo = model->texture->getImageInfo();
          descriptorWrites[1].pImageInfo = &imageInfo;

          // The updates are applied using vkUpdateDescriptorSets. It accepts two kinds of arrays
          // as parameters: an array of VkWriteDescriptorSet and an array of VkCopyDescriptorSet.
          // The latter can be used to copy descriptors to each other, as its name implies.
          vkUpdateDescriptorSets(device->device, (uint32_t)(descriptorWrites.size()),
                                 descriptorWrites.data(), 0, nullptr);
        }));

  colorImage = std::make_unique<ImageAttachment>(
      *device, *swapChain, swapChain->swapChainImageFormat,
      VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
      VK_IMAGE_ASPECT_COLOR_BIT);
  depthImage = std::make_unique<ImageAttachment>(*device, *swapChain, vps::findDepthFormat(*device),
                                                 VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                                                 VK_IMAGE_ASPECT_DEPTH_BIT);
  framebuffers = std::make_unique<Framebuffers>(
      *device, *swapChain, vps::getBaseRenderPass(),
      std::vector<VkImageView>{colorImage->imageView, depthImage->imageView});
}

void vpsBaseGraphicsEngine::destroy() {
  framebuffers.reset();
  depthImage.reset();
  colorImage.reset();
  descriptorPool.reset();
  vpsBaseGraphicsPipeline::destroy();
  vps::destroyBaseRenderPass();
  descriptorSetLayout.reset();

  swapChain.release();
  device.release();
}

const VkCommandBuffer vpsBaseGraphicsEngine::recordCommandBuffer(uint32_t currentFrame,
                                                                 uint32_t swapChainImageIndex) {
  const BaseGraphicsPipeline graphicsPipeline = vpsBaseGraphicsPipeline::get();
  const VkCommandBuffer commandBuffer = commandBuffers->commandBuffers[currentFrame];

  vkResetCommandBuffer(commandBuffer, 0);

  // Struct to begin a command buffer
  VkCommandBufferBeginInfo beginInfo{};
  beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

  // The pInheritanceInfo parameter is only relevant for secondary command buffers. It specifies
  // which state to inherit from the calling primary command buffers.
  beginInfo.pInheritanceInfo = nullptr;  // Optional

  // The flags parameter specifies how we’re going to use the command buffer. The following values
  // are available:
  // - VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT: The command buffer will be rerecorded right
  // after executing it once.
  // - VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT: This is a secondary command buffer that
  // will be entirely within a single render pass.
  // - VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT: The command buffer can be resubmitted while it
  // is also already pending execution.
  // None of these flags are applicable for us right now.
  beginInfo.flags = 0;  // Optional

  // If the command buffer was already recorded once, then a call to vkBeginCommandBuffer will
  // implicitly reset it. It’s not possible to append commands to a buffer at a later time.
  if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS)
    throw_exception("failed to begin recording command buffer!");

  // Drawing starts by beginning the render pass with vkCmdBeginRenderPass. The render pass is
  // configured using some parameters in a VkRenderPassBeginInfo struct.
  VkRenderPassBeginInfo renderPassInfo{};
  renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
  renderPassInfo.renderPass = vps::getBaseRenderPass();

  // We created a framebuffer for each swap chain image where it is specified as a color attachment
  // in the render pass. Thus we need to bind the framebuffer for the swapchain image we want to
  // draw to
  renderPassInfo.framebuffer = framebuffers->swapChainFramebuffers[swapChainImageIndex];

  renderPassInfo.renderArea.offset = {0, 0};
  renderPassInfo.renderArea.extent = swapChain->swapChainExtent;

  // The clear values to use for VK_ATTACHMENT_LOAD_OP_CLEAR, which we used as load operation for
  // the color attachment. I’ve defined the clear color to simply be black with 100% opacity
  std::array<VkClearValue, 2> clearValues{};
  clearValues[0].color = {{0.0f, 0.0f, 0.0f, 1.0f}};
  clearValues[1].depthStencil = {1.0f, 0};
  renderPassInfo.clearValueCount = (uint32_t)(clearValues.size());
  renderPassInfo.pClearValues = clearValues.data();

  // The functions that record commands can be recognized by their vkCmd prefix. They all return
  // void, so there will be no error handling until we’ve finished recording. The first parameter
  // for every command is always the command buffer to record the command to. The second parameter
  // specifies the details of the render pass we’ve just provided. The final parameter controls how
  // the drawing commands within the render pass will be provided. It can have one of two values:
  // - VK_SUBPASS_CONTENTS_INLINE: The render pass commands will be embedded in the primary command
  // buffer itself and no secondary command buffers will be executed.
  // - VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS: The render pass commands will be executed from
  // secondary command buffers.
  vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

  // The second parameter specifies if the pipeline object is a graphics or compute pipeline.
  vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                    graphicsPipeline.graphicsPipeline);

  // We specified viewport and scissor state for this pipeline to be dynamic. So we need to set
  // them in the command buffer before issuing our draw command:
  VkViewport viewport{};
  viewport.x = 0.0f;
  viewport.y = 0.0f;
  viewport.width = (float)(swapChain->swapChainExtent.width);
  viewport.height = (float)(swapChain->swapChainExtent.height);
  viewport.minDepth = 0.0f;
  viewport.maxDepth = 1.0f;
  vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

  VkRect2D scissor{};
  scissor.offset = {0, 0};
  scissor.extent = swapChain->swapChainExtent;
  vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

  vkCmdBindVertexBuffers(commandBuffer, 0, 1, &graphicsPipeline.buffer,
                         graphicsPipeline.vertexBuffersOffsets.data());

  vkCmdBindIndexBuffer(commandBuffer, graphicsPipeline.buffer, graphicsPipeline.indexBufferOffset,
                       VK_INDEX_TYPE_UINT32);

  for (size_t i = 0; i < graphicsPipeline.modelsVertexBufferOffsets.size(); i++) {
    // Unlike vertex and index buffers, descriptor sets are not unique to graphics pipelines.
    // Therefore we need to specify if we want to bind descriptor sets to the graphics or compute
    // pipeline. The next parameter is the layout that the descriptors are based on. The next three
    // parameters specify the index of the first descriptor set, the number of sets to bind, and the
    // array of sets to bind. The last two parameters specify an array of offsets that are used
    // for dynamic descriptors.
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            graphicsPipeline.pipelineLayout, 0, 1,
                            &descriptorSetsList[i]->descriptorSets[currentFrame], 0, nullptr);

    // Issue the draw command
    vkCmdDrawIndexed(commandBuffer, graphicsPipeline.modelsIndicesSizes[i], 1,
                     graphicsPipeline.modelsIndexBufferOffsets[i],
                     graphicsPipeline.modelsVertexBufferOffsets[i], 1);
  }

  // Ending the render pass
  vkCmdEndRenderPass(commandBuffer);

  // Ending the command buffer
  if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS)
    throw_exception("failed to record command buffer!");

  return commandBuffer;
}

void vpsBaseGraphicsEngine::onSwapChainReset(const SwapChain& swapChain_p) {
  swapChain.release();
  swapChain = std::make_unique<const SwapChain>(swapChain_p);

  colorImage = std::make_unique<ImageAttachment>(
      *device, *swapChain, swapChain->swapChainImageFormat,
      VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
      VK_IMAGE_ASPECT_COLOR_BIT);
  depthImage = std::make_unique<ImageAttachment>(*device, *swapChain, vps::findDepthFormat(*device),
                                                 VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                                                 VK_IMAGE_ASPECT_DEPTH_BIT);

  framebuffers = std::make_unique<Framebuffers>(
      *device, *swapChain, vps::getBaseRenderPass(),
      std::vector<VkImageView>{colorImage->imageView, depthImage->imageView});
}