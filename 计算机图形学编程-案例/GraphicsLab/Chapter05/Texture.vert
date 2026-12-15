#version 330 core

layout(location = 0) in vec3 position;
layout(location = 2) in vec2 uv;
uniform mat4 mvp;
uniform bool flipV;
uniform float repeatCount;
uniform float scroll;
out vec2 smoothUV;
noperspective out vec2 screenUV;

void main()
{
    gl_Position = mvp * vec4(position, 1.0);
    vec2 mapped = uv;
    if (flipV)
        mapped.y = 1.0 - mapped.y;

    // 以图像中心为锚点。重复三次后 [0,1] 扩大为 [-1,2]。
    mapped = (mapped - 0.5) * repeatCount + 0.5;
    mapped.y += scroll;

    // 两条路径在顶点处完全相等，差异只在光栅化插值时产生。
    smoothUV = mapped;
    screenUV = mapped;
}
