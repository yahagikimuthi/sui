#version 450

#extension GL_GOOGLE_include_directive : require

#include "macro.h"

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec4 a_color;

layout(location = 0) out vec4 v_color;

struct Fish {
    vec3 posWS;
    vec3 vel;
};

layout(std140, set = GLOBAL_SET, binding = GLOBAL_BINDING) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
}
ubo;

layout(std430, set = MATERIAL_SET, binding = MATERIAL_BINDING_FISH_COMP_OUT)
    buffer readonly FishData {
    Fish fishes[];
};

mat4 translate(mat4 m, vec3 v) {
    mat4 result = m;
    result[3]   = m[0] * v.x + m[1] * v.y + m[2] * v.z + m[3];
    return result;
}

void main() {
    Fish self  = fishes[gl_InstanceIndex];
    mat4 model = translate(mat4(1.0), self.posWS);

    vec4 posWS  = model * vec4(a_position, 1.0);
    gl_Position = ubo.proj * ubo.view * posWS;

    v_color = a_color;
}