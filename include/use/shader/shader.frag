#version 450

layout(location = 0) in vec3 v_posWS;
layout(location = 1) in vec3 v_normalWS;
layout(location = 2) in vec4 v_color;
layout(location = 3) in vec4 v_posLightSpace;

layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
    mat4 lightSpaceMatrix;
    vec3 lightDir;
}
ubo;

layout(set = 0, binding = 1) uniform sampler2D shadowMap;

float calcShadowPCF(vec4 posLightSpace, vec3 normal, vec3 lightDir) {
    vec3 projCoords = posLightSpace.xyz / posLightSpace.w;

    vec2  uv           = projCoords.xy * 0.5 + 0.5;
    float currentDepth = projCoords.z;

    if (currentDepth > 1.0 || uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) {
        return 0.0;
    }

    float bias = max(0.005 * (1.0 - dot(normal, lightDir)), 0.0005);

    vec2  texelSize = 1.0 / vec2(textureSize(shadowMap, 0));
    float shadow    = 0.0;

    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            vec2  offset       = vec2(float(x), float(y)) * texelSize;
            float closestDepth = texture(shadowMap, uv * offset).r;
            if (currentDepth - bias > closestDepth) {
                shadow += 1.0;
            }
        }
    }

    return shadow / 9.0;
}

vec4 calcLightedColor(vec4 baseColor, vec3 normalWS) {
    const vec3 lightColor = vec3(0.7, 0.75, 0.85);
    vec3       lightDir   = normalize(ubo.lightDir);

    float diff    = max(dot(normalWS, lightDir), 0.0);
    vec3  diffuse = diff * lightColor;
    vec3  ambient = 0.15 * lightColor;

    vec3 litRgb = (ambient + diffuse) * baseColor.rgb;
    return vec4(litRgb, baseColor.a);
}

vec4 calcLinedColor(vec4 baseColor, vec3 posWS) {
    vec2  coordPos = posWS.xz;
    vec2  grid     = abs(fract(coordPos - 0.5) - 0.5) / fwidth(coordPos);
    float line     = min(grid.x, grid.y);
    float mask     = 1.0 - min(line, 1.0);

    const vec4 lineColor = vec4(0.75, 0.78, 0.85, 1.0);
    return mix(baseColor, lineColor, mask);
}

void main() {
    vec3 N = normalize(v_normalWS);
    vec3 L = normalize(ubo.lightDir);

    float diff          = max(dot(N, L), 0.0);
    float shadow        = calcShadowPCF(v_posLightSpace, N, L);
    vec3  ambient       = 0.15 * vec3(v_color);
    vec3  diffuse       = (1.0 - shadow) * diff * vec3(v_color);
    vec4  shadowedColor = vec4(ambient + diffuse, v_color.a);

    vec4 lightedColor = calcLightedColor(shadowedColor, normalize(v_normalWS));
    outColor = abs(v_posWS.y) < 0.0001 ? calcLinedColor(lightedColor, v_posWS) : lightedColor;
}