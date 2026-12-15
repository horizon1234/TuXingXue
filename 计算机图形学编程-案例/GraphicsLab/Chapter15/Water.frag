#version 330 core

in vec3 world;
in vec4 clip;
out vec4 fragColor;
uniform sampler2D reflection;
uniform sampler2D transmission;
uniform sampler3D field;
uniform vec3 eye;
uniform float time;
uniform float strength;
uniform float reflectivity;
uniform bool distort;
uniform bool fresnel;
uniform bool showNormals;

float waveHeight(vec2 p)
{
    // 沿第三维推进并横向平移，得到既改变形状又向前行进的波纹。
    vec3 uvw = vec3(0.046 * p + vec2(0.0, -0.014 * time), time * 0.018);
    float ripple = texture(field, uvw).r - 0.5;
    return strength * (0.038 * ripple + 0.016 * sin(4.0 * p.x + 7.0 * p.y - time * 1.7));
}

vec3 waveNormal(vec2 p)
{
    // 从两个轴的中心差分得到高度梯度，水面 y = h(x,z) 的朝上法线为 (-hx,1,-hz)。
    const float d = 0.065;
    float dx = waveHeight(p + vec2(d, 0)) - waveHeight(p - vec2(d, 0));
    float dz = waveHeight(p + vec2(0, d)) - waveHeight(p - vec2(0, d));
    return normalize(vec3(-dx, 2.0 * d, -dz));
}

void main()
{
    vec3 N = waveNormal(world.xz);
    if (showNormals) {
        fragColor = vec4(0.5 * N + 0.5, 1.0);
        return;
    }

    // 与中间图使用相同的投影及视口。FBO 与片段坐标同向，无需再次上下翻转。
    vec2 uv = 0.5 * clip.xy / clip.w + 0.5;
    vec2 delta = distort ? 0.14 * N.xz : vec2(0.0);
    vec3 reflected = texture(reflection, clamp(uv + delta, 0.001, 0.999)).rgb;
    vec3 transmitted = texture(transmission, clamp(uv - delta, 0.001, 0.999)).rgb;

    // 空气与水的正视反射率约 0.02。用 Schlick 近似表现掠射角更强的倒影。
    vec3 V = normalize(eye - world);
    float cosine = clamp(dot(N, V), 0.0, 1.0);
    float F = fresnel ? 0.02 + 0.98 * pow(1.0 - cosine, 5.0) : reflectivity;
    vec3 color = mix(transmitted, reflected, F);
    vec3 L = normalize(vec3(0.3, 0.58, -1.0));
    float highlight = pow(max(dot(N, normalize(L + V)), 0.0), 96.0);
    fragColor = vec4(color + 0.35 * strength * highlight, 1.0);
}
