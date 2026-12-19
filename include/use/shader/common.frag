#version 450

#extension GL_GOOGLE_include_directive : require

#include "macro.h"

layout(location = 0) in vec2 v_texCoord;

layout(location = 0) out vec4 fragColor;

layout(set = SET_GLOBAL, binding = BINDING_GLOBAL_SAMPLER) uniform sampler texSampler;
layout(set = SET_MATERIAL, binding = BINDING_MATERIAL_TEXTURE) uniform texture2D colorTex;

void main() {
    fragColor = texture(sampler2D(colorTex, texSampler), v_texCoord);
}