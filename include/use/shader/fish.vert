#version 450

#extension GL_GOOGLE_include_directive : require

#include "macro.h"

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec4 a_color;

layout(location = 0) out vec4 v_color;

struct Fish {
    vec3 pos;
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

mat4 buildModelMatrix(vec3 pos, vec3 dir) {
    float lenSq = dot(dir, dir);
    mat3  rot   = mat3(1.0);

    if (lenSq > 1e-8) {
        vec3 fwd   = dir * inversesqrt(lenSq);
        vec3 refUp = (abs(fwd.y) > 0.999) ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 1.0, 0.0);

        vec3 right = normalize(cross(refUp, fwd));
        vec3 up    = cross(fwd, right);

        rot = mat3(right, up, fwd);
    }

    // スケールを各軸に掛けてから回転・平行移動をまとめる
    return mat4(vec4(rot[0], 0.0), vec4(rot[1], 0.0), vec4(rot[2], 0.0), vec4(pos, 1.0));
}

void main() {
    Fish self  = fishes[gl_InstanceIndex];
    mat4 model = buildModelMatrix(self.pos, self.vel);

    vec4 posWS  = model * vec4(a_position, 1.0);
    gl_Position = ubo.proj * ubo.view * posWS;

    v_color = a_color;
}