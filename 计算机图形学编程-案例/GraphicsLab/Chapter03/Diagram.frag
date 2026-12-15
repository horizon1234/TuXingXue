#version 330 core

in vec3 color;
out vec4 fragColor;

void main()
{
    // 本章用不透明色。二维图的覆盖顺序由 C++ 的提交次序决定。
    fragColor = vec4(color, 1.0);
}
