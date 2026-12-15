#version 330 core
in vec3 position;
uniform bool wire;
uniform bool terrain;
out vec4 fragColor;

void main()
{
    if (wire) {
        fragColor = vec4(0.05, 0.17, 0.27, 1.0);
        return;
    }
    // 利用相邻片段的坐标差得到当前三角形的法线，保留粗细网格的明暗差异。
    vec3 n = normalize(cross(dFdx(position), dFdy(position)));
    if (n.y < 0.0)
        n = -n;
    float light = 0.35 + 0.65 * max(dot(n, normalize(vec3(-0.7, 1.0, 0.3))), 0.0);
    vec3 ink = mix(vec3(0.15, 0.65, 0.94), vec3(1.0, 0.69, 0.29),
                   clamp(0.30 + position.y, 0.0, 1.0));
    if (terrain) {
        ink = mix(vec3(0.08, 0.50, 0.51), vec3(0.66, 0.84, 0.36), smoothstep(0.0, 0.32, position.y));
        ink = mix(ink, vec3(1.0, 0.96, 0.87), smoothstep(0.30, 0.55, position.y));
    }
    fragColor = vec4(ink * light, 1.0);
}
