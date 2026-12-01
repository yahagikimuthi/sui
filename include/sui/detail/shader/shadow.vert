#version 450

layout(location = 0) in vec3 a_position;

layout(set = 0, binding = 0, std140) uniform UniformBufferObject {
    mat4 lightSpaceMatrix;
    mat4 model;
}
ubo;

void main() {
    gl_Position = ubo.lightSpaceMatrix * ubo.model * vec4(a_position, 1.0);
}