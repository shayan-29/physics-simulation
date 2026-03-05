#include "application.hpp"

#include <iostream>

#include "debug-messenger.hpp"
#include "graphics/base-graphics-engine.hpp"
#include "utils/exception.hpp"
#include "utils/file.hpp"
#include "utils/memory.hpp"

Application::Application()
    : window(Window()),
      device(Device(window.surface)),
      swapChain(std::make_unique<SwapChain>(device, window)),
      camera(Camera(window)),
      graphicsAndComputeCommandPool(
          CommandPool(device,
                      vps::findQueueFamilies(device.physicalDevice, window.surface)
                          .graphicsAndComputeFamily.value(),
                      VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT)),
      computeCommandBuffers(
          CommandBuffers(device, graphicsAndComputeCommandPool, MAX_FRAMES_IN_FLIGHT)),
      computeDescriptorSetLayout(DescriptorSetLayout(
          device,
          []() -> std::vector<VkDescriptorSetLayoutBinding> {
            std::vector<VkDescriptorSetLayoutBinding> layoutBindings{};
            layoutBindings.resize(3);
            layoutBindings[0].binding = 2;
            layoutBindings[0].descriptorCount = 1;
            layoutBindings[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            layoutBindings[0].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;

            // We need two layout bindings for shader storage buffer objects, because the particle
            // positions are updated frame by frame based on a delta time. This means that each
            // frame needs to know about the last frames' particle positions, so it can update them
            // with a new delta time and write them to it’s own SSBO:
            layoutBindings[1].binding = 3;
            layoutBindings[1].descriptorCount = 1;
            layoutBindings[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            layoutBindings[1].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;

            layoutBindings[2].binding = 4;
            layoutBindings[2].descriptorCount = 1;
            layoutBindings[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            layoutBindings[2].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
            return layoutBindings;
          })),
      computePipeline(ComputePipeline(device,
                                      graphicsAndComputeCommandPool,
                                      computeDescriptorSetLayout,
                                      MAX_FRAMES_IN_FLIGHT)),
      computeDescriptorPool(DescriptorPool(device.device,
                                           MAX_FRAMES_IN_FLIGHT,
                                           []() -> std::vector<VkDescriptorPoolSize> {
                                             std::vector<VkDescriptorPoolSize> poolSizes{};
                                             poolSizes.resize(2);
                                             poolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
                                             poolSizes[0].descriptorCount = MAX_FRAMES_IN_FLIGHT;
                                             poolSizes[1].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
                                             poolSizes[1].descriptorCount =
                                                 MAX_FRAMES_IN_FLIGHT * 2;
                                             return poolSizes;
                                           })),
      computeDescriptorSets(DescriptorSets(
          device,
          computeDescriptorPool,
          computeDescriptorSetLayout,
          MAX_FRAMES_IN_FLIGHT,
          [this](uint32_t i, const VkDescriptorSet& descriptorSet) {
            std::vector<VkWriteDescriptorSet> descriptorWrites{};
            descriptorWrites.resize(3);
            VkDescriptorBufferInfo uniformBufferInfo{};
            uniformBufferInfo.buffer = computePipeline.buffer;
            uniformBufferInfo.offset = computePipeline.computeUboOffsets[i];
            uniformBufferInfo.range = sizeof(ComputeUniformBufferObject);
            descriptorWrites[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            descriptorWrites[0].dstSet = descriptorSet;
            descriptorWrites[0].dstBinding = 2;
            descriptorWrites[0].dstArrayElement = 0;
            descriptorWrites[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            descriptorWrites[0].descriptorCount = 1;
            descriptorWrites[0].pBufferInfo = &uniformBufferInfo;
            VkDescriptorBufferInfo storageBufferInfoLastFrame{};
            storageBufferInfoLastFrame.buffer = computePipeline.buffer;
            storageBufferInfoLastFrame.offset =
                computePipeline.shaderStorageOffsets[(i - 1) % MAX_FRAMES_IN_FLIGHT];
            storageBufferInfoLastFrame.range = sizeof(Particle) * PARTICLE_COUNT;
            descriptorWrites[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            descriptorWrites[1].dstSet = descriptorSet;
            descriptorWrites[1].dstBinding = 3;
            descriptorWrites[1].dstArrayElement = 0;
            descriptorWrites[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            descriptorWrites[1].descriptorCount = 1;
            descriptorWrites[1].pBufferInfo = &storageBufferInfoLastFrame;
            VkDescriptorBufferInfo storageBufferInfoCurrentFrame{};
            storageBufferInfoCurrentFrame.buffer = computePipeline.buffer;
            storageBufferInfoCurrentFrame.offset = computePipeline.shaderStorageOffsets[i];
            storageBufferInfoCurrentFrame.range = sizeof(Particle) * PARTICLE_COUNT;
            descriptorWrites[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            descriptorWrites[2].dstSet = descriptorSet;
            descriptorWrites[2].dstBinding = 4;
            descriptorWrites[2].dstArrayElement = 0;
            descriptorWrites[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            descriptorWrites[2].descriptorCount = 1;
            descriptorWrites[2].pBufferInfo = &storageBufferInfoCurrentFrame;
            vkUpdateDescriptorSets(device.device, (uint32_t)(descriptorWrites.size()),
                                   descriptorWrites.data(), 0, nullptr);
          })) {
  Sphere sphere = Sphere(5.0f);
  vps::indices indices = sphere.indices;
  indices.insert(indices.end(), sphere.lineIndices.begin(), sphere.lineIndices.end());

  models.push_back(std::make_unique<Model>(device, graphicsAndComputeCommandPool, vps::MESH_PATH,
                                           vps::TEXTURE_PATH));
  auto mesh = std::make_unique<Mesh>(sphere.vertices, sphere.indices);
  auto texture =
      std::make_unique<Texture>(device, graphicsAndComputeCommandPool, vps::TEXTURE_PATH);
  models.push_back(std::make_unique<Model>(mesh, texture));

  vpsBaseGraphicsEngine::create(device, *swapChain, graphicsAndComputeCommandPool, models,
                            MAX_FRAMES_IN_FLIGHT);

  // This function call allows us to set an arbitrary pointer to the given window. We're going
  // to attach this class instance since we'll be needing it for the callbacks
  glfwSetWindowUserPointer(window.window, this);

  // Attaching window callbacks
  glfwSetFramebufferSizeCallback(window.window, framebufferResizeCallback);
  glfwSetScrollCallback(window.window, scrollCallback);

  imageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
  renderFinishedSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
  graphicsInFlightFences.resize(MAX_FRAMES_IN_FLIGHT);
  computeInFlightFences.resize(MAX_FRAMES_IN_FLIGHT);
  computeFinishedSemaphores.resize(MAX_FRAMES_IN_FLIGHT);

  // Create info for creating semaphores
  VkSemaphoreCreateInfo semaphoreInfo{};
  semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

  // Create info for creating fences
  VkFenceCreateInfo fenceInfo{};
  fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  fenceInfo.flags =
      VK_FENCE_CREATE_SIGNALED_BIT;  // Initializing the fence to be in the signaled state

  for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    if (vkCreateSemaphore(device.device, &semaphoreInfo, nullptr, &imageAvailableSemaphores[i]) !=
            VK_SUCCESS ||
        vkCreateSemaphore(device.device, &semaphoreInfo, nullptr, &renderFinishedSemaphores[i]) !=
            VK_SUCCESS ||
        vkCreateFence(device.device, &fenceInfo, nullptr, &graphicsInFlightFences[i]) !=
            VK_SUCCESS) {
      throw_exception("failed to create graphics synchronization objects for a frame!");
    }
    if (vkCreateSemaphore(device.device, &semaphoreInfo, nullptr, &computeFinishedSemaphores[i]) !=
            VK_SUCCESS ||
        vkCreateFence(device.device, &fenceInfo, nullptr, &computeInFlightFences[i]) !=
            VK_SUCCESS) {
      throw_exception("failed to create compute synchronization objects for a frame!");
    }
  }
}

void Application::run() {
  // Looping until the window is closed
  while (!glfwWindowShouldClose(window.window)) {
    auto currentTime = std::chrono::high_resolution_clock::now();
    float dt =
        std::chrono::duration<float, std::chrono::seconds::period>(currentTime - frameStartTime)
            .count();
    frameStartTime = currentTime;

    glfwPollEvents();  // Processes pending events and then returns
    camera.handleKeyPress(dt);
    camera.handleMouse();
    drawFrame(dt);

    fps += 1;
    fpsTimer += dt;
    if (fpsTimer > 1.0) {
      std::cout << "FPS: " << (float)fps / fpsTimer << std::endl;
      fps = 0;
      fpsTimer = 0;
    }
  }

  //  Waiting for the logical device to finish operations before exiting mainLoop and destroying the
  //  window:
  vkDeviceWaitIdle(device.device);
}

void Application::destroy() {
  for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    vkDestroySemaphore(device.device, computeFinishedSemaphores[i], nullptr);
    vkDestroyFence(device.device, computeInFlightFences[i], nullptr);

    vkDestroySemaphore(device.device, renderFinishedSemaphores[i], nullptr);
    vkDestroySemaphore(device.device, imageAvailableSemaphores[i], nullptr);
    vkDestroyFence(device.device, graphicsInFlightFences[i], nullptr);
  }

  for (auto& model : models)
    model.reset();

  vpsBaseGraphicsEngine::destroy();
  computeDescriptorPool.destroy();
  computePipeline.destroy();
  computeDescriptorSetLayout.destroy();
  graphicsAndComputeCommandPool.destroy();
  swapChain.reset();
  device.destroy();
  window.destroy();
}

void Application::drawFrame(float dt) {
  // Compute submission
  // The vkWaitForFences function takes an array of fences and waits on the host for either any or
  // all of the fences to be signaled before returning. The VK_TRUE we pass here indicates that we
  // want to wait for all fences, but in the case of a single one it doesn’t matter. This function
  // also has a timeout parameter that we set to the maximum value of a 64 bit unsigned integer,
  // UINT64_MAX, which effectively disables the timeout.
  vkWaitForFences(device.device, 1, &computeInFlightFences[currentFrame], VK_TRUE, UINT64_MAX);

  // Updating the compute UBO for this frame
  ComputeUniformBufferObject cubo{};
  cubo.deltaTime = dt * 1000 * 2.0f;
  vps::updateUniformBufferObject(device, graphicsAndComputeCommandPool, cubo,
                                 computePipeline.computeUboOffsets[currentFrame],
                                 computePipeline.allocation, computePipeline.buffer);

  // Once we're certain we can work with the frame, we can reset the fence
  vkResetFences(device.device, 1, &computeInFlightFences[currentFrame]);

  // call vkResetCommandBuffer on the command buffer every frame to make sure it is able to be
  // recorded.
  vkResetCommandBuffer(computeCommandBuffers.commandBuffers[currentFrame], 0);

  // Record the commands that we want before submitting them
  computeCommandBuffers.recordComputeCommandBuffer(
      computePipeline, computeCommandBuffers.commandBuffers[currentFrame],
      computeDescriptorSets.descriptorSets[currentFrame], PARTICLE_COUNT / 256, 1, 1);

  VkSubmitInfo submitInfo{};
  submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &computeCommandBuffers.commandBuffers[currentFrame];
  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores = &computeFinishedSemaphores[currentFrame];

  if (vkQueueSubmit(device.computeQueue, 1, &submitInfo, computeInFlightFences[currentFrame]) !=
      VK_SUCCESS)
    throw_exception("failed to submit compute command buffer!");

  // Graphics submission
  vkWaitForFences(device.device, 1, &graphicsInFlightFences[currentFrame], VK_TRUE, UINT64_MAX);

  // Updating the graphics UBO for this frame
  GraphicsUniformBufferObject gubo{};
  gubo.model = glm::rotate(glm::mat4(1.0f), 0.0f, glm::vec3(0.0f, 0.0f, 1.0f));
  gubo.view = camera.getViewMatrix();
  gubo.proj = camera.getProjectionMatrix(swapChain->swapChainExtent.width,
                                         swapChain->swapChainExtent.height);
  vpsBaseGraphicsPipeline::updateUniformBufferObject(gubo, currentFrame);

  // We need to acquire an image from the swap chain.
  // The third parameter specifies a timeout in nanoseconds for an image to become available. Using
  // the maximum value of a 64 bit unsigned integer means we effectively disable the timeout.
  // The next two parameters specify synchronization objects that are to be signaled when the
  // presentation engine is finished using the image. That’s the point in time where we can start
  // drawing to it. It is possible to specify a semaphore, fence or both. We’re going to use our
  // imageAvailableSemaphores for that purpose here.
  uint32_t imageIndex;
  VkResult result =
      vkAcquireNextImageKHR(device.device, swapChain->swapChain, UINT64_MAX,
                            imageAvailableSemaphores[currentFrame], VK_NULL_HANDLE, &imageIndex);

  // We need to look out for the following results:
  // * VK_ERROR_OUT_OF_DATE_KHR: The swap chain has become incompatible with the surface and can no
  // longer be used for rendering. Usually happens after a window resize.
  // * VK_SUBOPTIMAL_KHR: The swap chain can still be used to successfully present to the surface,
  // but the surface properties are no longer matched exactly.
  if (result == VK_ERROR_OUT_OF_DATE_KHR) {
    recreateSwapChain();
    return;
  } else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
    throw_exception("failed to acquire swap chain image!");

  vkResetFences(device.device, 1, &graphicsInFlightFences[currentFrame]);

  std::vector<VkCommandBuffer> commandBuffers;
  commandBuffers.push_back(vpsBaseGraphicsEngine::recordCommandBuffer(currentFrame, imageIndex));

  // The first three parameters specify which semaphores to wait on before execution begins and in
  // which stage(s) of the pipeline to wait. We want to wait with writing colors to the image until
  // it’s available, so we’re specifying the stage of the graphics pipeline that writes to the color
  // attachment. These two arrays are parallel arrays
  VkSemaphore waitSemaphores[] = {computeFinishedSemaphores[currentFrame],
                                  imageAvailableSemaphores[currentFrame]};
  VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
                                       VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};

  // Queue submission and synchronization is configured through parameters in the VkSubmitInfo
  // structure.
  submitInfo = {};
  submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submitInfo.waitSemaphoreCount = 2;
  submitInfo.pWaitSemaphores = waitSemaphores;
  submitInfo.pWaitDstStageMask = waitStages;
  submitInfo.commandBufferCount = (uint32_t)commandBuffers.size();
  submitInfo.pCommandBuffers = commandBuffers.data();

  // The signalSemaphoreCount and pSignalSemaphores parameters specify which semaphores to signal
  // once the command buffers have finished execution. In our case we’re using the
  // renderFinishedSemaphores for that purpose.
  VkSemaphore signalSemaphores[] = {renderFinishedSemaphores[currentFrame]};
  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores = signalSemaphores;

  // We can now submit the command buffer to the graphics queue using vkQueueSubmit. The function
  // takes an array of VkSubmitInfo structures as argument for efficiency when the workload is much
  // larger. The last parameter references an optional fence that will be signaled when the command
  // buffers finish execution. This allows us to know when it is safe for the command buffer to be
  // reused, thus we want to give it graphicsInFlightFences. Now on the next frame, the CPU will
  // wait for this command buffer to finish executing before it records new commands into it.
  if (vkQueueSubmit(device.graphicsQueue, 1, &submitInfo, graphicsInFlightFences[currentFrame]) !=
      VK_SUCCESS)
    throw_exception("failed to submit draw command buffer!");

  // Submitting the result back to the swap chain to have it eventually show up on the screen.
  // We must specify which semaphores to wait on before presentation can happen, just like
  // VkSubmitInfo. Since we want to wait on the compute and graphics command buffer to finish
  // execution, we take the semaphores which will be signalled and wait on them, thus we use
  // `signalSemaphores`.
  VkPresentInfoKHR presentInfo{};
  presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
  presentInfo.waitSemaphoreCount = 1;
  presentInfo.pWaitSemaphores = signalSemaphores;

  // Specify the swapchain and the index to write the image to
  VkSwapchainKHR swapChains[] = {swapChain->swapChain};
  presentInfo.swapchainCount = 1;
  presentInfo.pSwapchains = swapChains;
  presentInfo.pImageIndices = &imageIndex;

  // There is one last optional parameter called pResults. It allows you to specify an array of
  // VkResult values to check for every individual swap chain if presentation was successful. It’s
  // not necessary if you’re only using a single swap chain, because you can simply use the return
  // value of the present function.
  presentInfo.pResults = nullptr;  // Optional

  // submits the request to present an image to the swap chain
  result = vkQueuePresentKHR(device.presentQueue, &presentInfo);

  // We need to look out for the following results:
  // * VK_ERROR_OUT_OF_DATE_KHR: The swap chain has become incompatible with the surface and can no
  // longer be used for rendering. Usually happens after a window resize.
  // * VK_SUBOPTIMAL_KHR: The swap chain can still be used to successfully present to the surface,
  // but the surface properties are no longer matched exactly.
  // Also, even though many drivers and platforms trigger VK_ERROR_OUT_OF_DATE_KHR automatically
  // after a window resize, it is not guaranteed to happen. That's why we also need to check the
  // framebufferResized flag
  if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || framebufferResized) {
    framebufferResized = false;
    recreateSwapChain();
  } else if (result != VK_SUCCESS)
    throw_exception("failed to present swap chain image!");

  currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void Application::recreateSwapChain() {
  // Retrieving the size of the current framebuffer
  int width = 0, height = 0;
  glfwGetFramebufferSize(window.window, &width, &height);

  // If the width and weight of the framebuffer is 0, that means the window is being minimized. We
  // obviously cannot work with this in the code, so for this case, we simply wait until the window
  // has been fully minimized before recreating the swap chain
  while (width == 0 || height == 0) {
    glfwGetFramebufferSize(window.window, &width, &height);
    glfwWaitEvents();
  }

  // Waiting until the device is idle with no tasks running on it
  vkDeviceWaitIdle(device.device);

  // In order to be able to create a new swap chain while the old one is still being drawn to, we
  // need to pass in the old swap chain as an argument over here. Only after we create the new swap
  // chain can we then delete the old swap chain and accordingly update the `swapChain` property
  swapChain = std::make_unique<SwapChain>(device, window, swapChain->swapChain);
  vpsBaseGraphicsEngine::onSwapChainReset(*swapChain);
}

void Application::framebufferResizeCallback(GLFWwindow* window, int width, int height) {
  // Interpretting the pointer attached to the given app as this class instance
  auto app = reinterpret_cast<Application*>(glfwGetWindowUserPointer(window));

  // Setting the frameBufferResized flag to true
  app->framebufferResized = true;
}

void Application::scrollCallback(GLFWwindow* window, double xOffset, double yOffset) {
  // Interpretting the pointer attached to the given app as this class instance
  auto app = reinterpret_cast<Application*>(glfwGetWindowUserPointer(window));

  app->camera.handleScroll(xOffset, yOffset);
}