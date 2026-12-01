#version 450

layout(location = 0) in vec3 a_position;

layout(push_constant, std140) uniform PushConstants {
    mat4 lightSpaceMatrix;
    mat4 model;
}
pc;

void main() {
    gl_Position = pc.lightSpaceMatrix * pc.model * vec4(a_position, 1.0);
}