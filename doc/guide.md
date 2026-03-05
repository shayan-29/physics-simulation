# Guide

This is what I believe to be the high level overview of the steps that are taken by the Vulkan application before rendering to your screen and how I've gone about implementing these steps.

## Flow

### Initialize a Window

The application must initialize a window to draw on.

- One common step for this is to use GLFW.

### Initialize the Vulkan Instance

In order to use the API, you must initialize the _Vulkan Instance_.

- Check _validation layer_ support
- Check required extensions support
  - Vulkan is a platform agnostic API, which means that you need extensions to interface with certain aspects of your OS (e.g., the window system).
  - The extensions specified here are global extensions which means they apply to the entire app.
- Initalize the _Vulkan Instance_ with these validation layers and extensions

### Debug Messenger Setup (Skip)

### Create Abstract Surface

Since Vulkan is platform agnostic, once you create something that is platform specific (e.g., a window), you need to create an abstract, general representation of it in order for the Vulkan API to interact with it. So, for our GLFW window, we must create an abstract _surface_ to represent it for the API.

### Choose a Physical Device (GPU), Create its Logical Representation, and Create Queue Families

You must select the hardware to issue rendering commands to, and since working with hardware is not platform agnostic, we must also create an abstract, general representation of it which we call a _logical device_

- Find and select a GPU
- Fetch the required queue families that the GPU supports
  - All operations in Vulkan require commands to be submitted to a queue, and there are different types of queues called queue families for different operations.
- Create a logical device to represent the physical device.
- Create a [Vulkan Memory Allocator](#vulkan-memory-allocator) from the logical device
- Use the logical device to create the actual queues belonging to the queue families (we usually only create a single queue per queue family)

### Create Swap Chain

The _swap chain_ contains the buffers of the actual images we'll draw to that will eventually be presented to the surface. It contains multiple buffers in order to synchronize the presentation of images with the monitor's refresh rate. We do not own these buffers or their images (the OS does), so we must borrow them in order to draw on them.

- Choose the optimal format (i.e., color space and pixel format of the images), present mode (the conditions for presenting images through [multiple buffering](https://en.wikipedia.org/wiki/Multiple_buffering)), and extent (the resolution of the images) for the swap chain
- Specify the buffers' size, image layers, and other specifications for the swap chain inside a _create info_
- Use the _create info_ from the previous step to create the actual swap chain
- Fetch and store references to the images in the swap chain
- Create [image views](#image-view) of the swap chain images

### Create a Command Pool

Commands in Vulkan, like drawing operations and memory transfers, are not executed directly using function calls. You have to record all of the operations you want to perform in _command buffer_ objects. However, we have to create a _command pool_ before we can create command buffers. Command pools manage the memory that is used to store the buffers, and command buffers are allocated from them.

- Create the command pool for commands belonging to the graphics queue family

### Create the Drawing Command Buffers

We need to create multiple command buffers that will later be used for the drawing operations.

- Create command buffers from the [command pool](#create-a-command-pool)

### Create Texture Image

Our application will later use textures to render onto 3D objects. In order to do so, we must load in an object's texture file and store it as a [vulkan image](#vulkan-image)

- Load in the image using the [STB](https://github.com/nothings/stb/tree/master) library
- Calculate the number of mip levels as $\lfloor{\log_2{\max\{w, h\}}}\rfloor + 1$, where $w$ is the width of the texture image and $h$ is the texture height of the image, for the texture's [mipmaps](https://en.wikipedia.org/wiki/Mipmap)
- Create a [staging buffer](#staging-buffer) and fill it with the pixel values of the texture image
- Create a [vulkan image](#vulkan-image) to represent the texture image
- Copy the staging buffer into the vulkan image

  - This involves two steps:

    - Transition the texture image to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`
    - Execute the buffer to image copy operation

    More details on this can be found at:
    https://docs.vulkan.org/tutorial/latest/06_Texture_mapping/00_Images.html#_transition_barrier_masks

- Generate the mipmaps of the texture image
  - See [this section](https://docs.vulkan.org/tutorial/latest/09_Generating_Mipmaps.html#_generating_mipmaps) to find out more on how to specifically generate mipmaps in Vulkan
- Create an [image view](#image-view) of the texture image

### Create Color Image Attachments

We need to create the [image attachments](#image-attachments) of the color channels for each swap chain image. The color attachments must be created in accordance to the swap chain image's color space.

- Create a [vulkan image](#vulkan-image) and its corresponding [image view](#image-view)

### Create Depth Image Attachments

We need to create the [image attachments](#image-attachments) of the depth channels for each swap chain image.

- Create a [vulkan image](#vulkan-image) and its corresponding [image view](#image-view)

### Create Texture Sampler

It is possible for shaders to read texels directly from images, but that is not very common when they are used as textures. Textures are usually accessed through [samplers](#samplers).

- Specify details of the sampler into a _create info_ struct which is then used to create the actual sampler.

### Create the Descriptor Set Layout

Create a [descriptor set layout](#descriptor-set-layout) with 2 bindings: a [Uniform Buffer Object (UBO)](#uniform-buffer-object) layout binding and a [sampler](#samplers) layout binding for the [texture sampler](#create-texture-sampler). This is these resources are stored in Vulkan memory like buffers and images but our shader programs need to be able to access them.

- Create a layout binding for the UBO
- Create a layout binding for the sampler
- Create a descriptor set layout and be sure to have bound the previous two bindings to it

### Create the Render Pass

A _render pass_ **tells** Vulkan about the [attachments](#image-attachments) that will be bound to the framebuffers and how to eventually render these attachments to the [swap chain](#create-swap-chain) images (NOTE: you don't bind the actual attachments to the framebuffers in the render pass. That is done when you actually create the framebuffers. The render pass is just responsible for telling Vulkan how to handle these attachments). You also specify how to resolve [multi-sampled](#multi-sampled-anti-aliasing) color images in the render pass if your application supports MSAAA?

- Specify details about the [color image attachment](#create-color-image-attachments) and the [depth image attachment](#create-depth-image-attachments)
  - More specifically, specify what to do before and after rendering to the attachments and what to do with the final combined layout produced by the framebuffers
- (Optional) specify how to resolve multi-sampled images
- Create _subpasses_, which are a sequence of post-processing operations to apply onto attachments. For now, we just simply combine the attachments to form a final image.
- Create the actual render pass with the previous specifications and subpasses

### Create the Graphics Pipeline

The [graphics pipeline](https://docs.vulkan.org/tutorial/latest/03_Drawing_a_triangle/02_Graphics_pipeline_basics/00_Introduction.html) is the sequence of operations that take the vertices and textures of your meshes all the way to the pixels in the render targets. You need to have created shaders (vertex and fragment shaders) using GLSL and compiled them to SPIR-V bytecode before entering this step.

- Load the shaders into the program and store them inside of _shader modules_ so they can be used by Vulkan
- Assign the shader modules to the specific stages in the graphics pipeline where they'll be used
- Specify the format of the vertex data that will be passed to the vertex shader
- Specify what kind of geometry will be drawn from the vertices and if primitive restart should be enabled
- Specify that the application should configure the [viewport and scissor state](https://docs.vulkan.org/tutorial/latest/03_Drawing_a_triangle/02_Graphics_pipeline_basics/02_Fixed_functions.html#_viewports_and_scissors) dynamically instead of keeping them fixed and baked into the graphics pipeline. This allows us to resize the window after the application has launched.
- Specify configs for the _rasterizer_, which takes the geometry created by the vertex shader and transofmrs them into fragments to be colored by the fragment shader.
  - Some notable configs include: how to fill in the polygons from the vertex shader's geometry, the [culling mode](https://en.wikipedia.org/wiki/Back-face_culling), whether to enable depth clamp, the line width, etc.
- Enable and configure [MSAA](#multi-sampled-anti-aliasing-msaa)
- Enable and configure _color blending_, which specifies how to blend the colors outputted from the fragment shader with the colors already in the frame buffer
- Create the pipeline layout. This contains the [descriptor set layouts](#create-the-descriptor-set-layout) that specify what resources from within our application that the shaders have access to.
- Specify the [depth and stencil state tests](https://docs.vulkan.org/tutorial/latest/07_Depth_buffering.html#_depth_and_stencil_state), which determine if a pixel should be rendered or discarded based on the values of its depth and stencil channels.
- Attach the [render pass](#create-the-render-pass) and create the actual graphics pipeline

### Create the Descriptor Pool and Allocate Descriptor Sets

The [descriptor sets](#descriptor-set) contain the actual resources that are to be used by the [descriptor](#descriptor) and they can only be allocated from a _descriptor pool_

- Create the descriptor pool based off the [descriptor set layout](#create-the-descriptor-set-layout)
  - You can allocate descriptor sets for multiple bindings from one descriptor pool
  - The pool size should be the number of frames you plan to render at once
- Create descriptor sets from the descriptor pool
  - Create a descriptor set for each frame that the app plans to render at once

### Create the Framebuffers

The _frame buffers_ provide the actual [image views](#image-view) for the [render pass's](#create-the-render-pass) image [attachments](#image-attachments)

- Create a unique framebuffer for each swap chain image
- Attach each swap chain image view to its corresponding framebuffer

### Create Synchronization Objects

Some synchronization objects such as semaphores and fences are required for rendering to make sure that frames are rendering and accessing resources in a synchronized manner

### Draw a Frame

Each new frame follows these steps:

- Wait for the the [synchronization objects](#create-synchronization-objects) to signal that they're ready
- Acquire an image from the swap chain
- Check if the swap chain needs to be recreated; if so, recreate the swap chain and skip this current frame; if not, continue with the rest of the draw steps. This can happen when the window is resized or something causes the previous swap chain state to become invalid.
- Calculate the new [MVP](https://www.opengl-tutorial.org/beginners-tutorials/tutorial-3-matrices/) transformation based on the current frame and update the [UBO](#uniform-buffer-object).
- Begin recording commands to the _draw command buffer_ for the swap chain image. The current commands are:
  - Begin the [renderpass](#create-the-render-pass) and its subpasses on the [framebuffer](#create-the-framebuffers) containing the attachments of the current swap chain image
  - Bind the [graphics pipeline](#create-the-graphics-pipeline) to the framebuffer from the previous step
  - Bind the vertex and index buffers of the geometry that is to be transformed (from the UBO and any other post processing) and rendered
  - Set the [viewport and scissor state](https://docs.vulkan.org/tutorial/latest/03_Drawing_a_triangle/02_Graphics_pipeline_basics/02_Fixed_functions.html#_viewports_and_scissors)
  - Bind the descriptor set containing the resources that the shaders from the graphics pipeline need to access
  - Issue the draw command
- Submit the _draw command buffer_ and the synchronization objects to the [graphics queue](#choose-a-physical-device-gpu-create-its-logical-representation-and-create-queue-families) and signal whenever the command buffer is ready to be reused

## Glossary

### Vulkan Memory Allocator

We're going to directly allocate and deallocate parts of different memory for the application, and to help handle this efficiently, we'll be using the [Vulkan Memory Allocator (VMA)](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator) library. This requires us to initalize an _allocator_ from a logical device which then be used for allocating/deallocating memory across the app.

### [Buffer](https://en.wikipedia.org/wiki/Data_buffer)

A buffer is just a region of memory to dynamically store data into (think like an array, or a continous sequence of memory).

### Staging Buffer

A _staging buffer_ is a temporary buffer that the CPU has direct access to. It's primarily used to temporarily store some data that the application itself can easily access before transferring that data elsewhere (e.g., the GPU's VRAM). Since this data is stored in CPU-accessible memory and not, say, VRAM, working with this buffer is relatively slow, which is why it should have a small lifespan.

In our applications, we'll be using [VMA](#vulkan-memory-allocator) to handle the staging buffer's memory

### Vulkan Image

A _vulkan image_ operates quite similarly to a [buffer](#buffer) in Vulkan except with some key differences (e.g., specifying image layouts), and as the name suggests, they're optimized to store image data compared to general buffers which can store any raw form of data (even image data).

### Image View

An image view is a wrapper of a [vulkan image](#vulkan-image) that contains additional metadata of it that allows the Vulkan API to access it

### Image Attachments

Each image has a set of maps that represent some per-pixel data. These are called the image's _attachments_ (think of image channels, like RGB channels).

The images that we need to draw to reside in the [swap chain](#create-swap-chain), so say, for example, we borrow an 600x800 image to draw on. We'll need to create additional 600x800 maps representing the RGB channels (assuming our image's format is in RGB space), the depth channels, and so on to represent the specific data of each individual pixel.

### Samplers

Samplers apply filtering and transformations on images to compute the final color that it then reads into shader programs. See [this section](https://docs.vulkan.org/tutorial/latest/06_Texture_mapping/01_Image_view_and_sampler.html#_samplers) for more details.

### Descriptor

A descriptor is a way for shaders to freely access resources like buffers and images. Usage of descriptors consists of three parts:

- Specify a descriptor set layout during pipeline creation

- Allocate a descriptor set from a descriptor pool

- Bind the descriptor set during rendering

#### Descriptor Set Layout

The descriptor set layout specifies the types of resources that are going to be accessed by the graphics pipeline, just like how a render pass specifies the types of [image attachments](#image-attachments) that will be accessed.

#### Descriptor Set

A descriptor set specifies the actual buffer or image resources that will be bound to the descriptors, just like how a framebuffer specifies the actual [image views](#image-view) to bind to render pass [attachments](#image-attachments). The descriptor set is then bound for the drawing commands just like the vertex buffers and framebuffer.

### Uniform Buffer Object

A [buffer](#buffer) object that is used to store uniform data for a shader program. In our application, this buffer will contain the [model-view-projection (MVP)](https://www.opengl-tutorial.org/beginners-tutorials/tutorial-3-matrices/) transormation matrices that the vertex shader will apply to each vertex every frame. See [this OpenGL article](https://www.khronos.org/opengl/wiki/Uniform_Buffer_Object) on it for more details.

### Multi-Sampled Anti-Aliasing (MSAA)

[Multi-sampled anti-aliasing](https://en.wikipedia.org/wiki/Multisample_anti-aliasing) is one of the ways to perform anti-aliasing. It works by combining the fragment shader results of multiple polygons that rasterize to the same pixel. This mainly occurs along edges, which is also where the most noticeable aliasing artifacts occur.
