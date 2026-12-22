// This file is part of sui.

// Copyright © 2026 yahagikimuthi

// sui is free software: you can redistribute it and/or modify it under the terms of the GNU General
// Public License as published by the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// sui is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
// Public License for more details.

// You should have received a copy of the GNU General Public License along with sui; see the file
// COPYING. If not, see <https://www.gnu.org/licenses/>.

#version 450

#extension GL_GOOGLE_include_directive : require

#include "macro.h"

layout(location = 0) in vec3 v_posWS;
layout(location = 1) in vec3 v_normalWS;
layout(location = 2) in vec2 v_texCoord;

layout(location = 0) out vec4 fragColor;

layout(set = SET_GLOBAL, binding = BINDING_GLOBAL_SAMPLER) uniform sampler texSampler;

layout(std140, set = SET_GLOBAL, binding = BINDING_GLOBAL_CAMERA) uniform Camera {
    mat4 view;
    mat4 proj;
    vec3 cameraPos;
}
ubo;

layout(set = SET_MATERIAL, binding = BINDING_MATERIAL_TEXTURE) uniform texture2D colorTex;

void main() {
    vec3        norm     = normalize(v_normalWS);
    const vec3  lightDir = normalize(vec3(0.5, 1.0, 0.3));
    float       diff     = max(dot(lightDir, norm), 0.0);
    const float ambient  = 0.035;

    vec4 baseColor    = texture(sampler2D(colorTex, texSampler), v_texCoord);
    vec3 lightedColor = baseColor.rgb * (ambient + diff * 0.65);

    float       dist       = length(v_posWS - ubo.cameraPos);
    const float fogStart   = 20.f;
    const float fogEnd     = 110.f;
    float       fogFactor  = clamp((dist - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
    vec3        fogColor   = vec3(CLEAR_COLOR_R, CLEAR_COLOR_G, CLEAR_COLOR_B);
    vec3        finalColor = mix(lightedColor, fogColor, fogFactor);

    fragColor = vec4(finalColor, baseColor.a);
}