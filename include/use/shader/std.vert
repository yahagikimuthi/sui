#version 450

#extension GL_GOOGLE_include_directive : require

#include "macro.h"

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec4 a_color;

layout(location = 0) out vec4 v_color;

layout(std140, set = SET_GLOBAL, binding = BINDING_GLOBAL_CAMERA) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
}
ubo;

layout(std140, push_constant) uniform PushConstant {
    mat4 model;
}
push;

void main() {
    vec4 posWS  = push.model * vec4(a_position, 1.0);
    gl_Position = ubo.proj * ubo.view * posWS;

    v_color = a_color;
}