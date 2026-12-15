#version 330 core

in vec3 worldNormal;
in vec2 texCoord;
uniform int mode;
uniform bool edgePass;
out vec4 fragColor;

void main()
{
    if (edgePass) {
        // 边线有自己的绘制过程，不会改变下方曲面的顶点属性。
        fragColor = vec4(0.035, 0.09, 0.18, 1.0);
        return;
    }

    vec3 n = normalize(worldNormal);
    if (mode == 1) {
        // 分量为负时直接写入颜色会被截断，先将 [-1,1] 映射到 [0,1]。
        fragColor = vec4(n * 0.5 + 0.5, 1.0);
        return;
    }

    // 用一个固定方向让曲率容易辨认。第 7 章将进一步拆分光照各项。
    float facing = dot(n, normalize(vec3(-0.4, 0.7, 0.6)));
    vec3 color = mix(vec3(0.22, 0.36, 0.84), vec3(0.35, 1.0, 0.83), 0.5 + 0.5 * facing);
    if (mode == 2) {
        // 直接用 UV 作画，检查纹理接缝与极区拉伸，无需额外图片。
        vec2 cell = floor(texCoord * vec2(12.0, 6.0));
        if (mod(cell.x + cell.y, 2.0) < 1.0)
            color = vec3(1.0, 0.76, 0.43);
    }
    fragColor = vec4(color * (0.70 + 0.30 * facing), 1.0);
}
