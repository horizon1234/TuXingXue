#version 330 core

in vec3 world;
in vec3 local;
in vec3 surfaceNormal;
out vec4 fragColor;

uniform int part;
uniform sampler3D field;
uniform float time;
uniform vec3 eye;
uniform float attenuation;
uniform float caustics;

vec3 horizon()
{
    // 远景固定在世界中。同样的山脊和太阳也会出现在镜像中。
    float x = world.x;
    float y = world.y;
    vec3 color = mix(vec3(1.0, 0.84, 0.63), vec3(0.3, 0.66, 0.98), smoothstep(0.0, 6.0, y));
    float sun = length(world.xy - vec2(4.8, 3.3));
    color = mix(color, vec3(1.0, 0.99, 0.82), 1.0 - smoothstep(0.95, 1.02, sun));
    if (y < 1.45 + 0.55 * sin(x) + 0.35 * cos(2.6 * x))
        color = vec3(0.37, 0.60, 0.74);
    if (y < 0.62 + 0.32 * cos(1.5 * x))
        color = vec3(0.12, 0.43, 0.55);
    return color;
}

vec3 poolFloor()
{
    vec2 p = world.xz;
    vec2 tile = p * 1.65;
    // 棋盘与白色砖缝用于追踪水面扭曲。远处逐渐消除小于像素的格纹。
    float parity = mod(floor(tile.x) + floor(tile.y), 2.0);
    vec2 edge = abs(fract(tile) - 0.5);
    vec3 base = mix(vec3(0.02, 0.46, 0.64), vec3(0.12, 0.73, 0.77), parity);
    base += 0.17 * smoothstep(0.46, 0.50, max(edge.x, edge.y));
    base = mix(base, vec3(0.07, 0.60, 0.71), smoothstep(0.12, 0.65, length(fwidth(tile))));

    // 教材 15.6 的近似思路。两族弯曲的细亮线模拟光线汇聚，强度由滑块控制。
    vec2 q = p * 5.3;
    float noiseValue = texture(field, vec3(0.038 * p, time * 0.02)).r;
    vec2 waves = sin(q + 1.4 * sin(q.yx * 0.8 + time) + 2.4 * noiseValue);
    float lines = pow(max(abs(waves.x), abs(waves.y)), 32.0);
    base += caustics * lines * vec3(0.56, 0.75, 0.64);

    // 从入水点开始估计水中路程。相机已经在水下时，全段都在水中。
    float fraction = eye.y < 0.0 ? 1.0 : -world.y / (eye.y - world.y);
    float path = length(eye - world) * fraction;
    float visibility = exp(-attenuation * path);
    return mix(vec3(0.035, 0.34, 0.46), base, visibility);
}

void main()
{
    if (part == 0) {
        fragColor = vec4(horizon(), 1.0);
    } else if (part == 3) {
        fragColor = vec4(poolFloor(), 1.0);
    } else {
        // 给漂浮物绘制简单的分区颜色和高光，便于辨认原物与镜像。
        vec3 base = vec3(1.0, 0.52, 0.11);
        if (part == 1) {
            float angle = atan(local.z, local.x);
            base = cos(angle * 4.0) > 0.0 ? vec3(1.0, 0.22, 0.15) : vec3(1.0, 0.93, 0.70);
        }
        vec3 N = normalize(surfaceNormal);
        vec3 L = normalize(vec3(0.55, 0.8, 0.55));
        float specular = pow(max(dot(N, normalize(L + vec3(0, 0.35, 1))), 0.0), 32.0);
        vec3 color = base * (0.43 + 0.57 * max(dot(N, L), 0.0)) + 0.56 * specular;
        fragColor = vec4(color, 1.0);
    }
}
