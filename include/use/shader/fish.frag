#version 450

#extension GL_GOOGLE_include_directive : require

#include "macro.h"

layout(location = 0) in vec3 a_normalWS;
layout(location = 1) in vec2 a_texCoord;

layout(location = 0) out vec4 fragColor;

layout(set = SET_MATERIAL, binding = BINDING_FISH_GRAPHICS_TEXTURE) uniform texture2D colorTex;
layout(set = SET_MATERIAL, binding = BINDING_FISH_GRAPHICS_SAMPLER) uniform sampler texSampler;

void main() {
    fragColor = texture(sampler2D(colorTex, texSampler), a_texCoord);
}