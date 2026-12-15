#version 330 core

in vec3 point;
in vec3 worldNormal;
in vec4 fromLight;
uniform vec3 light;
uniform vec3 eyeDirection;
uniform sampler2D depthMap;
uniform int material;
uniform int radius;
uniform float bias;
uniform bool castShadows;
uniform bool showMask;
out vec4 fragColor;

float visibility()
{
    // 透视除法之后才可把光源的 NDC 映到深度图的 [0,1]。
    vec3 q = (fromLight.xyz / fromLight.w) * 0.5 + 0.5;
    vec2 texel = 1.0 / vec2(textureSize(depthMap, 0));

    // 本例光源相机的上方向指向世界 +Y 的投影。在水平地面上，
    // 沿图像上方走一个纹元，接收点也离光更远。宽核要补偿这段斜率。
    float slope = material == 0 ? 9.0 / (14.0 * 1.25) : 0.0;
    float lit = 0.0;
    for (int y = -radius; y <= radius; ++y) {
        for (int x = -radius; x <= radius; ++x) {
            vec2 offset = vec2(x, y) * texel;
            float nearest = texture(depthMap, q.xy + offset).r;
            float depth = q.z + slope * offset.y;
            lit += depth - bias <= nearest ? 1.0 : 0.0;
        }
    }
    // PCF 平均的是每次比较的结果。半径为零时只访问中心纹元。
    float side = float(2 * radius + 1);
    return lit / (side * side);
}

vec3 pigment()
{
    if (material == 1) return vec3(1.0, 0.49, 0.17);
    if (material == 2) return vec3(0.13, 0.78, 0.77);
    // 地砖为估计物体高度和阴影位移提供尺度。
    vec2 tile = point.xz * 2.0;
    float alternate = mod(floor(tile.x) + floor(tile.y), 2.0);
    return mix(vec3(0.71, 0.81, 0.94), vec3(0.86, 0.91, 0.99), alternate);
}

void main()
{
    float lit = castShadows ? visibility() : 1.0;
    vec3 n = normalize(worldNormal);
    float diffuse = max(dot(n, light), 0.0);
    vec3 halfway = normalize(light + eyeDirection);
    float shine = pow(max(dot(n, halfway), 0.0), 56.0);
    if (material == 0 || diffuse == 0.0)
        shine = 0.0;

    // 阴影只挡住直接光。保留环境分量，阴影区仍能看清棋盘格。
    vec3 color = pigment() * (0.29 + 0.86 * diffuse * lit) + 0.63 * shine * lit;
    fragColor = vec4(showMask ? vec3(lit) : color, 1.0);
}
