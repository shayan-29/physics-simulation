//VERTEX SHADER
#version 450

// set=0 specified the exact descriptor set to bind to this UBO
// binding specifies the index containing this object's data, which was stored from the vulkan
// program (NOTE: The default set is 0, so you don't have to explicitly put set=0)
layout(set = 0, binding = 0) uniform UniformBufferObject {
    mat4 model;
    mat4 view;
    mat4 proj;
} ubo;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec3 inNormal;
layout(location = 3) in vec2 inTexCoord;

layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec2 fragTexCoord;

void main() {
    gl_Position = ubo.proj * ubo.view * ubo.model * vec4(inPosition, 1.0);
    fragColor = inColor;
    fragTexCoord = inTexCoord;
}

//layout(location = 0) in vec2 inPosition;
//layout(location = 1) in vec4 inColor;

//layout(location = 0) out vec3 fragColor;

//void main() {

    //gl_PointSize = 14.0;
    //gl_Position = vec4(inPosition.xy, 1.0, 1.0);
    //fragColor = inColor.rgb;
//}