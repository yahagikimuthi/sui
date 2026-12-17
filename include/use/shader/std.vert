#version 450

#extension GL_GOOGLE_include_directive : require

#include "macro.h"

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec4 a_color;

layout(location = 0) out vec4 v_color;

layout(std140, set = GLOBAL_SET, binding = GLOBAL_BINDING) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
}
ubo;

layout(std140, push_constant) uniform PushConstant {
    mat4 model;
}
push;

mat4 translate(mat4 m, vec3 v) {
    mat4 result = m;
    result[3]   = m[0] * v.x + m[1] * v.y + m[2] * v.z + m[3];
    return result;
}

void main() {
    vec4 posWS  = push.model * vec4(a_position, 1.0);
    gl_Position = ubo.proj * ubo.view * posWS;

    v_color = a_color;
}