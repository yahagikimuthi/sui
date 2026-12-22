// This file is part of sui.

// Copyright © 2026 yahagikimuthi

// sui is free software: you can redistribute it and/or modify it under the terms of the GNU
// General Public License as published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.

// sui is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even
// the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
// Public License for more details.

// You should have received a copy of the GNU General Public License along with sui; see the
// file COPYING. If not, see <https://www.gnu.org/licenses/>.

#version 450

#extension GL_GOOGLE_include_directive : require

#include "macro.h"

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec2 a_texCoord;

layout(location = 0) out vec3 v_posWS;
layout(location = 1) out vec3 v_normalWS;
layout(location = 2) out vec2 v_texCoord;

layout(std140, set = SET_GLOBAL, binding = BINDING_GLOBAL_CAMERA) uniform Camera {
    mat4 view;
    mat4 proj;
    vec3 cameraPos;
}
ubo;

layout(std140, push_constant) uniform PushConstant {
    mat4 model;
}
push;

void main() {
    vec4 posWS  = push.model * vec4(a_position, 1.0);
    gl_Position = ubo.proj * ubo.view * posWS;

    v_posWS    = posWS.xyz;
    v_normalWS = mat3(push.model) * a_normal;
    v_texCoord = a_texCoord;
}