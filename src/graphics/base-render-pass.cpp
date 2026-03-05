#include "graphics/base-render-pass.hpp"

#include <memory>

#include "utils/exception.hpp"
#include "utils/image.hpp"

// We need to specify the framebuffer attachments (i.e., the individual components (e.g., RGB
// components, depth component, etc.) of the actual images in the swap chain) referenced by the
// pipeline stages and their usage. We also need to specify how many color and depth buffers there
// will be, how many samples to use for each of them and how their contents should be handled
// throughout the rendering operations. All of this info is wrapped in this render pass object.
static VkRenderPass renderPass;

static std::unique_ptr<const Device> device;
static std::unique_ptr<const SwapChain> swapChain;

void vps::createBaseRenderPass(const Device& device_p, const SwapChain& swapChain_p) {
  device = std::make_unique<const Device>(device_p);
  swapChain = std::make_unique<const SwapChain>(swapChain_p);

  // We create a reference to attachments to use for subpasses. We right now only have one one
  // subpass with one attachment. The `attachment` attribute specifies the index of the attachment
  // to reference and the layout specifies the new layout to apply to the attachment *only* when
  // used by this subpass
  VkAttachmentReference colorAttachmentRef{};
  colorAttachmentRef.attachment = 0;  // Specifying the attachment index to be 0 since we only have
                                      // 1 framebuffer attachment right now
  colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

  VkAttachmentReference depthAttachmentRef{};
  depthAttachmentRef.attachment = 1;
  depthAttachmentRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

  // The render pass now has to be instructed to resolve multisampled color images into a regular
  // attachment. Create a new attachment reference that will point to the color buffer which will
  // serve as the resolve target:
  VkAttachmentReference colorAttachmentResolveRef{};
  colorAttachmentResolveRef.attachment = 2;
  colorAttachmentResolveRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

  // Creating a single subpass
  VkSubpassDescription subpass{};
  subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  subpass.colorAttachmentCount = 1;
  subpass.pColorAttachments = &colorAttachmentRef;
  subpass.pDepthStencilAttachment = &depthAttachmentRef;
  subpass.pResolveAttachments = &colorAttachmentResolveRef;

  // Remember that the subpasses in a render pass automatically take care of image layout
  // transitions. These transitions are controlled by subpass dependencies, which specify memory and
  // execution dependencies between subpasses. We have only a single subpass right now, but the
  // operations right before and right after this single subpass (i.e., at the beginning and end of
  // the render pass) also count as implicit "subpasses". There are two built-in dependencies that
  // handle the subpasses at the beginning and end of a render pass, but they may occur at the wrong
  // time, so now we have to explicitly create our own dependencies.
  // The first two fields specify the indices of the dependency and the dependent subpass. The
  // special value VK_SUBPASS_EXTERNAL refers to the implicit subpass before or after the render
  // pass depending on whether it is specified in srcSubpass or dstSubpass. The index 0 refers to
  // our subpass, which is the first and only one. The dstSubpass must always be higher than
  // srcSubpass to prevent cycles in the dependency graph (unless one of the subpasses is
  // VK_SUBPASS_EXTERNAL).
  VkSubpassDependency dependency{};
  dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
  dependency.dstSubpass = 0;

  // Specify the operations to wait on (srcStageMask) and the stages in which these operations occur
  // (srcAccessMask). We need to wait for the swap chain to finish reading from the image before we
  // can access it. This can be accomplished by waiting on the color attachment output stage itself.
  dependency.srcStageMask =
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
  dependency.srcAccessMask =
      VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

  // The operations that should wait on the render pass are in the color attachment stage and
  // involve the writing of the color attachment. These settings will prevent the transition from
  // happening until it’s actually necessary (and allowed): when we want to start writing colors to
  // it.
  dependency.dstStageMask =
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
  dependency.dstAccessMask =
      VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

  //  we need to tell Vulkan about the framebuffer attachments that will be used while rendering. In
  //  our app, we have a single color buffer attachment that is represented by one of the images
  //  from the swap chain.
  VkAttachmentDescription colorAttachment{};
  colorAttachment.format = swapChain_p.swapChainImageFormat;  // The format of the attachment should
                                                              // match the swap chain's image format

  colorAttachment.samples = device_p.msaaSamples;

  // The loadOp and storeOp determine what to do with the data in the attachment before rendering
  // and after rendering. We have the following choices for loadOp:
  // * VK_ATTACHMENT_LOAD_OP_LOAD: Preserve the existing contents of the attachment
  // * VK_ATTACHMENT_LOAD_OP_CLEAR: Clear the values to a constant at the start
  // * VK_ATTACHMENT_LOAD_OP_DONT_CARE: Existing contents are undefined; we don’t care about them
  //
  // In our case we're going to use the clear operation to clear the framebuffer to black before
  // drawing a new frame. There are only two possibilities for the storeOp:
  // * VK_ATTACHMENT_STORE_OP_STORE: Rendered contents will be stored in memory and can be read
  // later
  // * VK_ATTACHMENT_STORE_OP_DONT_CARE: Contents of the framebuffer will be undefined after the
  // rendering operation We’re interested in seeing the rendered triangle on the screen, so we’re
  // going with the store operation here.
  colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

  // Our application won’t do anything with the stencil buffer, so the results of loading and
  // storing are irrelevant.
  colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;

  // See the bottom of this
  // [section](https://docs.vulkan.org/tutorial/latest/03_Drawing_a_triangle/02_Graphics_pipeline_basics/03_Render_passes.html#_attachment_description)
  colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

  // Multisampled images cannot be presented directly. We first need to resolve them to a regular
  // image. This requirement does not apply to the depth buffer, since it won’t be presented at any
  // point. Therefore we will have to add only one new attachment for color which is a so-called
  // resolve attachment:
  colorAttachment.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

  VkAttachmentDescription colorAttachmentResolve{};
  colorAttachmentResolve.format = swapChain_p.swapChainImageFormat;
  colorAttachmentResolve.samples = VK_SAMPLE_COUNT_1_BIT;
  colorAttachmentResolve.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  colorAttachmentResolve.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  colorAttachmentResolve.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  colorAttachmentResolve.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  colorAttachmentResolve.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  colorAttachmentResolve.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

  VkAttachmentDescription depthAttachment{};
  depthAttachment.format = vps::findDepthFormat(device_p);
  depthAttachment.samples = device_p.msaaSamples;
  depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  depthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  depthAttachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

  // Creating the render pass
  std::array<VkAttachmentDescription, 3> attachments = {colorAttachment, depthAttachment,
                                                        colorAttachmentResolve};
  VkRenderPassCreateInfo renderPassInfo{};
  renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
  renderPassInfo.attachmentCount = (uint32_t)(attachments.size());
  renderPassInfo.pAttachments = attachments.data();
  renderPassInfo.subpassCount = 1;
  renderPassInfo.pSubpasses = &subpass;
  renderPassInfo.dependencyCount = 1;
  renderPassInfo.pDependencies = &dependency;

  if (vkCreateRenderPass(device_p.device, &renderPassInfo, nullptr, &renderPass) != VK_SUCCESS)
    throw_exception("failed to create render pass!");
}

const VkRenderPass vps::getBaseRenderPass() {
  return renderPass;
}

void vps::destroyBaseRenderPass() {
  if (device != nullptr && renderPass != VK_NULL_HANDLE) {
    vkDestroyRenderPass(device->device, renderPass, nullptr);
    renderPass = VK_NULL_HANDLE;
    device.release();
    swapChain.release();
  }
}