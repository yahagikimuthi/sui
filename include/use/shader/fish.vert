#version 450

#extension GL_GOOGLE_include_directive : require

#include "macro.h"

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec4 a_color;

layout(location = 0) out vec3 v_posWS;
layout(location = 1) out vec3 v_normalWS;
layout(location = 2) out vec4 v_color;

struct Fish {
    vec3 pos;
    vec3 velocity;
};

layout(std140, set = GLOBAL_SET, binding = GLOBAL_BINDING) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
}
ubo;

layout(std430, set = MATERIAL_SET, binding = MATERIAL_BINDING_FISH_COMP_OUT) buffer readonly FishData {
    Fish fishes[];
};

mat4 translate(mat4 m, vec3 v) {
    mat4 result = m;
    result[3] = m[0] * v.x + m[1] * v.y + m[2] * v.z + m[3];
    return result;
}

void main() {
    Fish self = fishes[gl_InstanceIndex];
    mat4 model = translate(mat4(1.0), self.pos);

    vec4 posWS  = model * vec4(a_position, 1.0);
    v_posWS     = posWS.xyz;
    gl_Position = ubo.proj * ubo.view * posWS;

    // 以下の式は法線ベクトルと接線ベクトルの内積に基づいて計算した結果、
    // 法線ベクトルに書けるべきmodel行列が、push.modelの逆行列の転置である数学的事実に基づく。
    // 拡大縮小、特に横方向だけ2倍などすると、法線ベクトルも横方向に引っ張られるので斜めに傾く。
    // しかし、それを行わないのであればpush.modelをそのまま使えば良い。
    // mat3 normalMat = transpose(inverse(mat3(push.model)));
    // v_normalWS     = normalMat * a_normal;

    // model行列には次の役割がある
    // 左上の3x3部分は拡大縮小
    // 右側の列は平行移動
    // 下側は射影や同時座標系(通常0,0,0,1)
    // ベクトルであることが重要なため、右側の場所情報は不要なため、mat3にキャストする
    v_normalWS = mat3(model) * a_normal;

    v_color = a_color;
}