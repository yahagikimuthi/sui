#version 450

#extension GL_GOOGLE_include_directive : require

#include "macro.h"

layout(location = 0) in vec3 v_normalWS;
layout(location = 1) in vec2 v_texCoord;

layout(location = 0) out vec4 fragColor;

layout(set = SET_GLOBAL, binding = BINDING_GLOBAL_SAMPLER) uniform sampler texSampler;
layout(set = SET_MATERIAL, binding = BINDING_MATERIAL_TEXTURE) uniform texture2D colorTex;

void main() {
    vec3        norm     = normalize(v_normalWS);
    const vec3  lightDir = normalize(vec3(0.5, 1.0, 0.3));
    float       diff     = max(dot(lightDir, norm), 0.0);
    const float ambient  = 0.035;

    vec4 baseColor    = texture(sampler2D(colorTex, texSampler), v_texCoord);
    vec3 lightedColor = baseColor.rgb * (ambient + diff * 0.65);

    fragColor = vec4(lightedColor, baseColor.a);
}