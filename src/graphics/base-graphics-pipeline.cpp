#include "graphics/base-graphics-pipeline.hpp"
#include "graphics/base-render-pass.hpp"
#include "helpers/one-time-command-buffer.hpp"
#include "utils/exception.hpp"
#include "utils/file.hpp"
#include "utils/math.hpp"
#include "utils/memory.hpp"
#include "utils/vector.hpp"

#ifdef NDEBUG
static const bool debugMode = false;
#else
static const bool debugMode = true;
#endif

static BaseGraphicsPipeline graphicsPipeline;

static std::unique_ptr<const Device> device;
static std::unique_ptr<const CommandPool> graphicsCommandPool;

void createBuffer(const std::vector<std::unique_ptr<Model>>& models,
                  const uint32_t framesInFlight) {
  std::vector<vps::vertices> verticesList;
  std::vector<vps::indices> indicesList;

  size_t vertexOffset = 0;
  size_t indexOffset = 0;
  for (auto& model : models) {
    graphicsPipeline.modelsVertexBufferOffsets.push_back(vertexOffset);
    graphicsPipeline.modelsIndexBufferOffsets.push_back(indexOffset);

    verticesList.push_back(model->mesh->vertices);
    indicesList.push_back(model->mesh->indices);

    auto vSize = model->mesh->vertices.size();
    auto iSize = model->mesh->indices.size();

    vertexOffset += vSize;
    indexOffset += iSize;

    graphicsPipeline.modelsVerticesSizes.push_back(vSize);
    graphicsPipeline.modelsIndicesSizes.push_back(iSize);
  }

  vps::vertices verticesFlattened = vps::flatten(verticesList);
  graphicsPipeline.indices = vps::flatten(indicesList);

  // Our buffer will contain both of our single vertex and input buffers, so its size must be both
  // of their sizes combined
  VkDeviceSize verticesSize = 0;
  VkDeviceSize indicesSize = 0;

  if (verticesFlattened.size() > 0)
    verticesSize = sizeof(verticesFlattened[0]) * verticesFlattened.size();
  if (graphicsPipeline.indices.size() > 0)
    indicesSize = sizeof(graphicsPipeline.indices[0]) * graphicsPipeline.indices.size();

  // In order to properly access the buffer data, the buffer should reside in the GPU's local
  // memory, where the CPU doesn't have access to it. However, we have the buffer data (e.g.,
  // vertices, indices) right now stored in the CPU's memory, so we need to create a staging
  // buffer as a temporary buffer that the CPU can access to store the buffer data and then
  // transfer the staging buffer to the GPU's memory.
  VkBuffer stagingBuffer;
  VmaAllocation stagingAllocation;
  VkDeviceSize stagingBufferSize = verticesSize + indicesSize;
  vps::createBuffer(device->allocator, stagingBufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                    stagingBuffer, stagingAllocation,
                    VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT);

  // Setting the offsets in which the buffer data should be allocated within the stagingAllocator
  graphicsPipeline.vertexBuffersOffsets.push_back(0);
  graphicsPipeline.indexBufferOffset = verticesSize;

  // Copying over the buffer data to the staging buffer from the CPU
  vmaCopyMemoryToAllocation(device->allocator, verticesFlattened.data(), stagingAllocation,
                            graphicsPipeline.vertexBuffersOffsets[0], verticesSize);
  vmaCopyMemoryToAllocation(device->allocator, graphicsPipeline.indices.data(), stagingAllocation,
                            graphicsPipeline.indexBufferOffset, indicesSize);

  // We plan on updating the UBO with transformation matrices every frame, so there's no point in us
  // staging it. Instead we'll write directly to it in the GPU buffer every frame.
  // We need to allocate the UBOs at an offset in buffer, but the vulkan spec states that UBOs must
  // be allocated at an offset that is a multiple of
  // VkPhysicalDeviceLimits::minUniformBufferOffsetAlignment. So we need to fetch this value from
  // the physical device properties
  VkPhysicalDeviceProperties deviceProperties;
  vkGetPhysicalDeviceProperties(device->physicalDevice, &deviceProperties);
  VkDeviceSize minUboOffsetAlignment = deviceProperties.limits.minUniformBufferOffsetAlignment;

  VkDeviceSize uboSize = sizeof(GraphicsUniformBufferObject);

  // Storing the offsets for where the UBOs will be allocated
  for (size_t i = 0; i < framesInFlight; i++) {
    // Determining the byte offset of where the previous buffers ended
    VkDeviceSize prevOffset;
    if (i == 0)
      prevOffset = verticesSize + indicesSize;
    else
      prevOffset = graphicsPipeline.graphicsUboOffsets[i - 1] + uboSize;

    graphicsPipeline.graphicsUboOffsets.push_back(
        vps::roundToNextNearestMultiple(prevOffset, minUboOffsetAlignment));
  }

  // We must update the buffer size of the GPU's buffer to accomodate the UBOs
  VkDeviceSize bufferSize = graphicsPipeline.graphicsUboOffsets[framesInFlight - 1] + uboSize;

  // Creating the pipeline buffer. Since we're storing the uniform buffers along with the vertex and
  // index buffers, we need to do some persistent memory mapping to this buffer which requires us to
  // add in hella VMA flags. See [this
  // section](https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/usage_patterns.html#usage_patterns_advanced_data_uploading)
  // for more details on this for uniform buffers
  vps::createBuffer(device->allocator, bufferSize,
                    VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
                        VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                    graphicsPipeline.buffer, graphicsPipeline.allocation,
                    VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                        VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT |
                        VMA_ALLOCATION_CREATE_MAPPED_BIT);

  // Copying the data in the staging buffer into the GPU's buffer
  if (graphicsCommandPool != nullptr)
    OneTimeCommandBuffer(*device, *graphicsCommandPool, [=](VkCommandBuffer& commandBuffer) {
      vps::copyBuffer(commandBuffer, stagingBuffer, graphicsPipeline.buffer, stagingBufferSize);
    });

  // Destroying the staging buffer
  vmaDestroyBuffer(device->allocator, stagingBuffer, stagingAllocation);
}

void vpsBaseGraphicsPipeline::create(const Device& device_p,
                                     const CommandPool& graphicsCommandPool_p,
                                     const DescriptorSetLayout& descriptorSetLayout,
                                     const std::vector<std::unique_ptr<Model>>& models,
                                     uint32_t numOfFrames) {
  device = std::make_unique<const Device>(device_p);
  graphicsCommandPool = std::make_unique<const CommandPool>(graphicsCommandPool_p);

  // Creating paths of the spv byte code we need to read
  std::filesystem::path vertShaderPath(
      vps::findPaths(vps::ASSETS_DIR, std::regex(".+\\.vert.spv"))[0]);
  std::filesystem::path fragShaderPath(
      vps::findPaths(vps::ASSETS_DIR, std::regex(".+\\.frag.spv"))[0]);

  // Loading the byte code of the shaders
  auto vertShaderCode = vps::readFile(vertShaderPath);
  auto fragShaderCode = vps::readFile(fragShaderPath);

  // The compilation and linking of the SPIR-V bytecode to machine code for execution by the GPU
  // doesn’t happen until the graphics pipeline is created. That means that we’re allowed to
  // destroy the shader modules, which we do at the end of this function as soon as pipeline
  // creation is finished, which is why we’ll make them local variables instead of class
  // members:
  VkShaderModule vertShaderModule = vps::createShaderModule(device_p, vertShaderCode);
  VkShaderModule fragShaderModule = vps::createShaderModule(device_p, fragShaderCode);

  // Clearing the buffers
  vertShaderCode.clear();
  fragShaderCode.clear();

  // To actually use the shaders we’ll need to assign them to a specific pipeline stage through
  // VkPipelineShaderStageCreateInfo structures as part of the actual pipeline creation process.
  VkPipelineShaderStageCreateInfo vertShaderStageInfo{};
  vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
  vertShaderStageInfo.module = vertShaderModule;

  //  the function inside the shader file itself to invoke, known as the entrypoint. That means that
  //  it’s possible to combine multiple fragment shaders into a single shader module and use
  //  different entry points to differentiate between their behaviors.
  vertShaderStageInfo.pName = "main";

  // There is one more optional member, pSpecializationInfo, which we won’t be using here, but is
  // worth discussing. It allows you to specify values for shader constants. You can use a single
  // shader module where its behavior can be configured at pipeline creation by specifying different
  // values for the constants used in it. This is more efficient than configuring the shader using
  // variables at render time, because the compiler can do optimizations like eliminating if
  // statements that depend on these values. If you don’t have any constants like that, then you can
  // set the member to nullptr, which our struct initialization does automatically.

  VkPipelineShaderStageCreateInfo fragShaderStageInfo{};
  fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
  fragShaderStageInfo.module = fragShaderModule;
  fragShaderStageInfo.pName = "main";

  VkPipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};

  // The VkPipelineVertexInputStateCreateInfo structure describes the format of the vertex data that
  // will be passed to the vertex shader. It describes this in roughly two ways:
  // * Bindings: spacing between data and whether the data is per-vertex or per-instance (see
  // [instancing](https://en.wikipedia.org/wiki/Geometry_instancing))
  // * Attribute descriptions: type of the attributes passed to the vertex shader, which binding to
  // load them from and at which offset
  VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
  vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
  auto bindingDescription = Vertex::getBindingDescription();
  auto attributeDescriptions = Vertex::getAttributeDescriptions();
  vertexInputInfo.vertexBindingDescriptionCount = 1;
  vertexInputInfo.vertexAttributeDescriptionCount = (uint32_t)(attributeDescriptions.size());
  vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
  vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions.data();

  // The VkPipelineInputAssemblyStateCreateInfo struct describes two things: what kind of geometry
  // will be drawn from the vertices and if primitive restart should be enabled. The former is
  // specified in the topology member and can have values like:
  // * VK_PRIMITIVE_TOPOLOGY_POINT_LIST: points from vertices
  // * VK_PRIMITIVE_TOPOLOGY_LINE_LIST: line from every 2 vertices without reuse
  // * VK_PRIMITIVE_TOPOLOGY_LINE_STRIP: the end vertex of every line is used as start vertex for
  // the next line
  // * VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST: triangle from every 3 vertices without reuse
  // * `VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP `: the second and third vertex of every triangle are
  // used as first two vertices of the next triangle Normally, the vertices are loaded from the
  // vertex buffer by index in sequential order, but with an element buffer you can specify the
  // indices to use yourself. This allows you to perform optimizations like reusing vertices. If you
  // set the primitiveRestartEnable member to VK_TRUE, then it’s possible to break up lines and
  // triangles in the _STRIP topology modes by using a special index of 0xFFFF or 0xFFFFFFFF.
  VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
  inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
  inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  inputAssembly.primitiveRestartEnable = VK_FALSE;

  // While most of the pipeline state needs to be baked into the pipeline state, a limited amount of
  // the state can actually be changed without recreating the pipeline at draw time. Examples are
  // the size of the viewport, line width and blend constants. This will cause the configuration of
  // these values to be ignored and you will be able (and required) to specify the data at drawing
  // time. This results in a more flexible setup and is very common for things like viewport and
  // scissor state.
  // While viewports define the transformation from the image to the framebuffer, scissor rectangles
  // define in which regions pixels will actually be stored. Any pixels outside the scissor
  // rectangles will be discarded by the rasterizer. They function like a filter rather than a
  // transformation.
  // Opting for setting the viewport and scissor rectangle as a dynamic state set in the command
  // buffer
  std::vector<VkDynamicState> dynamicStates{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dynamicState{};
  dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
  dynamicState.dynamicStateCount = (uint32_t)(dynamicStates.size());
  dynamicState.pDynamicStates = dynamicStates.data();

  // Specifying the number of viewports and scissor states our app will have
  VkPipelineViewportStateCreateInfo viewportState{};
  viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
  viewportState.viewportCount = 1;
  viewportState.scissorCount = 1;

  // The rasterizer takes the geometry that is shaped by the vertices from the vertex shader and
  // turns it into fragments to be colored by the fragment shader
  VkPipelineRasterizationStateCreateInfo rasterizer{};
  rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;

  // If depthClampEnable is set to VK_TRUE, then fragments that are beyond the near and far planes
  // are clamped to them as opposed to discarding them. This is useful in some special cases like
  // shadow maps. Using this requires enabling a GPU feature.
  rasterizer.depthClampEnable = VK_FALSE;

  // If rasterizerDiscardEnable is set to VK_TRUE, then geometry never passes through the rasterizer
  // stage. This basically disables any output to the framebuffer.
  rasterizer.rasterizerDiscardEnable = VK_FALSE;

  // The polygonMode determines how fragments are generated for geometry. The following modes are
  // available:
  // * VK_POLYGON_MODE_FILL: fill the area of the polygon with fragments
  // * VK_POLYGON_MODE_LINE: polygon edges are drawn as lines
  // * VK_POLYGON_MODE_POINT: polygon vertices are drawn as points
  // Using any mode other than fill requires enabling a GPU feature.
  rasterizer.polygonMode = VK_POLYGON_MODE_FILL;

  // The lineWidth member is straightforward, it describes the thickness of lines in terms of number
  // of fragments. The maximum line width that is supported depends on the hardware and any line
  // thicker than 1.0f requires you to enable the wideLines GPU feature.
  rasterizer.lineWidth = 1.0f;

  // The cullMode variable determines the type of face culling to use. You can disable culling, cull
  // the front faces, cull the back faces or both. The frontFace variable specifies the vertex order
  // for faces to be considered front-facing and can be clockwise or counterclockwise. See:
  // https://en.wikipedia.org/wiki/Back-face_culling
  rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;
  rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;

  // The rasterizer can alter the depth values by adding a constant value or biasing them based on a
  // fragment’s slope. This is sometimes used for shadow mapping, but we won’t be using it. Just set
  // depthBiasEnable to VK_FALSE.
  rasterizer.depthBiasEnable = VK_FALSE;
  rasterizer.depthBiasConstantFactor = 0.0f;  // Optional
  rasterizer.depthBiasClamp = 0.0f;           // Optional
  rasterizer.depthBiasSlopeFactor = 0.0f;     // Optional

  // The VkPipelineMultisampleStateCreateInfo struct configures multisampling, which is one of the
  // ways to perform anti-aliasing. It works by combining the fragment shader results of multiple
  // polygons that rasterize to the same pixel. This mainly occurs along edges, which is also where
  // the most noticeable aliasing artifacts occur. Because it doesn’t need to run the fragment
  // shader multiple times if only one polygon maps to a pixel, it is significantly less expensive
  // than simply rendering to a higher resolution and then downscaling. Enabling it requires
  // enabling a GPU feature.
  VkPipelineMultisampleStateCreateInfo multisampling{};
  multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
  multisampling.rasterizationSamples = device_p.msaaSamples;
  multisampling.sampleShadingEnable = VK_TRUE;  // enable sample shading in the pipeline
  multisampling.minSampleShading = .2f;  // min fraction for sample shading; closer to one->smoother

  // See this
  // [section](https://docs.vulkan.org/tutorial/latest/03_Drawing_a_triangle/02_Graphics_pipeline_basics/02_Fixed_functions.html#_color_blending)
  // to best understand color blend
  VkPipelineColorBlendAttachmentState colorBlendAttachment{};
  colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
  colorBlendAttachment.blendEnable = VK_TRUE;
  colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
  colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
  colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
  colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
  colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
  colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;

  // See this
  // [section](https://docs.vulkan.org/tutorial/latest/03_Drawing_a_triangle/02_Graphics_pipeline_basics/02_Fixed_functions.html#_color_blending)
  // to best understand color blend
  VkPipelineColorBlendStateCreateInfo colorBlending{};
  colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
  colorBlending.logicOpEnable = VK_FALSE;
  colorBlending.logicOp = VK_LOGIC_OP_COPY;  // Optional
  colorBlending.attachmentCount = 1;
  colorBlending.pAttachments = &colorBlendAttachment;
  colorBlending.blendConstants[0] = 0.0f;  // Optional
  colorBlending.blendConstants[1] = 0.0f;  // Optional
  colorBlending.blendConstants[2] = 0.0f;  // Optional
  colorBlending.blendConstants[3] = 0.0f;  // Optional

  VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
  pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  pipelineLayoutInfo.pushConstantRangeCount = 0;
  pipelineLayoutInfo.pPushConstantRanges = nullptr;

  pipelineLayoutInfo.setLayoutCount = 1;
  pipelineLayoutInfo.pSetLayouts = &descriptorSetLayout.descriptorSetLayout;

  if (vkCreatePipelineLayout(device_p.device, &pipelineLayoutInfo, nullptr,
                             &graphicsPipeline.pipelineLayout) != VK_SUCCESS)
    throw_exception("failed to create pipeline layout!");

  // See https://docs.vulkan.org/tutorial/latest/07_Depth_buffering.html#_depth_and_stencil_state
  VkPipelineDepthStencilStateCreateInfo depthStencil{};
  depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
  depthStencil.depthTestEnable = VK_TRUE;
  depthStencil.depthWriteEnable = VK_TRUE;
  depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
  depthStencil.depthBoundsTestEnable = VK_FALSE;
  depthStencil.minDepthBounds = 0.0f;  // Optional
  depthStencil.maxDepthBounds = 1.0f;  // Optional
  depthStencil.stencilTestEnable = VK_FALSE;
  depthStencil.front = {};  // Optional
  depthStencil.back = {};   // Optional

  // Creating the actual vulkan graphics pipeline.
  VkGraphicsPipelineCreateInfo pipelineInfo{};
  pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
  pipelineInfo.stageCount = 2;
  pipelineInfo.layout = graphicsPipeline.pipelineLayout;
  pipelineInfo.pStages = shaderStages;
  pipelineInfo.pVertexInputState = &vertexInputInfo;
  pipelineInfo.pInputAssemblyState = &inputAssembly;
  pipelineInfo.pViewportState = &viewportState;
  pipelineInfo.pRasterizationState = &rasterizer;
  pipelineInfo.pMultisampleState = &multisampling;
  pipelineInfo.pDepthStencilState = &depthStencil;
  pipelineInfo.pColorBlendState = &colorBlending;
  pipelineInfo.pDynamicState = &dynamicState;
  pipelineInfo.renderPass = vps::getBaseRenderPass();
  pipelineInfo.subpass = 0;

  // Vulkan allows you to create a new graphics pipeline by deriving from an existing pipeline. The
  // idea of pipeline derivatives is that it is less expensive to set up pipelines when they have
  // much functionality in common with an existing pipeline and switching between pipelines from the
  // same parent can also be done quicker. You can either specify the handle of an existing pipeline
  // with basePipelineHandle or reference another pipeline that is about to be created by index with
  // basePipelineIndex. Right now there is only a single pipeline, so we’ll simply specify a null
  // handle and an invalid index. These values are only used if the
  // VK_PIPELINE_CREATE_DERIVATIVE_BIT flag is also specified in the flags field of
  // VkGraphicsPipelineCreateInfo.
  pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;  // Optional
  pipelineInfo.basePipelineIndex = -1;               // Optional

  if (vkCreateGraphicsPipelines(device_p.device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr,
                                &graphicsPipeline.graphicsPipeline) != VK_SUCCESS)
    throw_exception("failed to create graphics pipeline!");

  vkDestroyShaderModule(device_p.device, fragShaderModule, nullptr);
  vkDestroyShaderModule(device_p.device, vertShaderModule, nullptr);

  createBuffer(models, numOfFrames);
}

void vpsBaseGraphicsPipeline::destroy() {
  if (device != nullptr && device->allocator != nullptr && device->device != nullptr) {
    if (graphicsPipeline.buffer != nullptr && graphicsPipeline.allocation != nullptr) {
      vmaDestroyBuffer(device->allocator, graphicsPipeline.buffer, graphicsPipeline.allocation);
      graphicsPipeline.buffer = nullptr;
      graphicsPipeline.allocation = nullptr;
    }

    if (graphicsPipeline.graphicsPipeline != nullptr) {
      vkDestroyPipeline(device->device, graphicsPipeline.graphicsPipeline, nullptr);
      graphicsPipeline.graphicsPipeline = nullptr;
    }

    if (graphicsPipeline.pipelineLayout != nullptr) {
      vkDestroyPipelineLayout(device->device, graphicsPipeline.pipelineLayout, nullptr);
      graphicsPipeline.pipelineLayout = nullptr;
    }

    device.release();
    graphicsCommandPool.release();
  }
}

const BaseGraphicsPipeline vpsBaseGraphicsPipeline::get() {
  return graphicsPipeline;
}

void vpsBaseGraphicsPipeline::updateUniformBufferObject(const GraphicsUniformBufferObject& gubo,
                                                        uint32_t currentFrame) {
  if (device != nullptr && graphicsCommandPool != nullptr &&
      graphicsPipeline.graphicsUboOffsets.size() > currentFrame &&
      graphicsPipeline.allocation != nullptr & graphicsPipeline.buffer != nullptr)
    vps::updateUniformBufferObject(*device, *graphicsCommandPool, gubo,
                                   graphicsPipeline.graphicsUboOffsets[currentFrame],
                                   graphicsPipeline.allocation, graphicsPipeline.buffer);
}