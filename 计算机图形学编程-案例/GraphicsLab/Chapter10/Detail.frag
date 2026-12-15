#version 330 core
in vec2 texCoord;
in vec3 worldPoint;
in vec3 baseNormal;
uniform mat4 model;
uniform sampler2D surfaceMap;
uniform int mode;
uniform float frequency;
uniform float amplitude;
uniform vec3 light;
uniform int preview;
uniform bool flipGreen;
uniform bool edges;
uniform float segments;
out vec4 fragColor;

vec3 bump(vec3 n)
{
    // 给球面添加起伏的纬线。求 y + 0.12 sin(5x) 的梯度，去掉径向分量，
    // 剩下的向量在球面切平面内，能够改变着色方向并保持球的轮廓。
    float phase = frequency * (worldPoint.y + 0.12 * sin(5.0 * worldPoint.x));
    vec3 gradient = vec3(0.60 * cos(5.0 * worldPoint.x), 1.0, 0.0);
    vec3 tangentSlope = gradient - n * dot(gradient, n);
    return normalize(n - tangentSlope * amplitude * cos(phase));
}

vec3 mappedNormal(vec3 n)
{
    vec3 local = texture(surfaceMap, texCoord).rgb * 2.0 - 1.0;
    if (flipGreen)
        local.y = -local.y;

    // 网格的 U 沿局部 +X。变换切线，再用右手定则构造副切线。
    vec3 t = normalize(mat3(model) * vec3(1.0, 0.0, 0.0));
    vec3 b = normalize(cross(n, t));
    mat3 tbn = mat3(t, b, n);
    return normalize(tbn * local);
}

float gridLine()
{
    // 画出每个四边形网格的经纬线，按屏幕导数近似恒定线宽。
    vec2 coord = texCoord * segments;
    vec2 distance = abs(fract(coord + 0.5) - 0.5) / max(fwidth(coord), vec2(0.0001));
    return 1.0 - smoothstep(0.0, 0.85, min(distance.x, distance.y));
}

void main()
{
    vec3 n = normalize(baseNormal);
    vec3 pigment = vec3(0.15, 0.75, 0.69);
    if (mode == 0) {
        n = bump(n);
        pigment = vec3(1.0, 0.51, 0.15);
    } else if (mode == 1) {
        if (preview == 1) {
            fragColor = vec4(texture(surfaceMap, texCoord).rgb, 1.0);
            return;
        }
        if (preview == 0)
            n = mappedNormal(n);
    } else {
        // 对实际移动后的世界坐标求屏幕导数，得到当前三角面的几何法线。
        n = normalize(cross(dFdx(worldPoint), dFdy(worldPoint)));
        // 取沿原平面法线的投影，面板旋转时各顶点的着色高度仍能保持一致。
        float elevation = dot(worldPoint, normalize(baseNormal));
        pigment = mix(vec3(0.08, 0.46, 0.57), vec3(1.0, 0.84, 0.42),
                      smoothstep(-0.20, 0.20, elevation));
    }

    vec3 h = normalize(light + vec3(0.0, 0.0, 1.0));
    float diffuse = max(dot(light, n), 0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(n, h), 0.0), 40.0) : 0.0;
    vec3 color = pigment * (0.27 + diffuse) + specular * 0.58;
    if (edges)
        color = mix(color, vec3(0.07, 0.14, 0.24), gridLine() * 0.8);
    fragColor = vec4(color, 1.0);
}
