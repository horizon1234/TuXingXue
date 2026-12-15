// 兼容路径由 C++ 追加到 GLSL 330 源码。用片段坐标模拟 8×8 分组，
// 设备没有实际派发计算工作组，因此这里无需图像存储和跨阶段屏障。
in vec2 uv;
out vec4 fragColor;

void main()
{
    uvec2 pixel = uvec2(uv * extent);
    vec3 color = lesson == 0
        ? tileColor(pixel / 8u, pixel % 8u)
        : tracePixel(vec2(pixel) + 0.5);
    fragColor = vec4(color, 1.0);
}
