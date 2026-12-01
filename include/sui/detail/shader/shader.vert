#version 450

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec4 a_color;

layout(location = 0) out vec3 v_posWS;
layout(location = 1) out vec3 v_normalWS;
layout(location = 2) out vec4 v_color;
layout(location = 3) out vec4 v_posLightSpace;

layout(set = 0, binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
    mat4 lightSpaceMatrix;
    vec3 lightDir;
}
ubo;

layout(push_constant, std430) uniform PushConstants {
    mat4 model;
}
push;

void main() {
    vec4 posWS  = push.model * vec4(a_position, 1.0);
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
    v_normalWS = mat3(push.model) * a_normal;

    v_posLightSpace = ubo.lightSpaceMatrix * posWS;

    v_color = a_color;
}