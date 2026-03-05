#include "graphics/framebuffers.hpp"

#include "utils/exception.hpp"

Framebuffers::Framebuffers(const Device& device,
                           const SwapChain& swapChain,
                           const VkRenderPass& renderPass,
                           const std::vector<VkImageView>& attachments_p)
    : device(device) {
  swapChainFramebuffers.resize(swapChain.swapChainImageViews.size());
  for (size_t i = 0; i < swapChain.swapChainImageViews.size(); i++) {
    auto attachments = attachments_p;
    attachments.push_back(swapChain.swapChainImageViews[i]);

    VkFramebufferCreateInfo framebufferInfo{};
    framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    framebufferInfo.renderPass = renderPass;

    framebufferInfo.attachmentCount = (uint32_t)attachments.size();
    framebufferInfo.pAttachments = attachments.data();

    framebufferInfo.width = swapChain.swapChainExtent.width;
    framebufferInfo.height = swapChain.swapChainExtent.height;
    framebufferInfo.layers = 1;

    if (vkCreateFramebuffer(device.device, &framebufferInfo, nullptr, &swapChainFramebuffers[i]) !=
        VK_SUCCESS)
      throw_exception("failed to create framebuffer!");
  }
}

Framebuffers::~Framebuffers() {
  destroy();
}

void Framebuffers::destroy() {
  if (device.device != nullptr) {
    for (auto framebuffer : swapChainFramebuffers)
      vkDestroyFramebuffer(device.device, framebuffer, nullptr);
    swapChainFramebuffers.clear();
  }
}
