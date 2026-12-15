#version 330 core

uniform vec2 center;
uniform float pointSize;

void main()
{
    // w = 1 时，透视除法不改变 x 和 y。点的边长使用帧缓冲像素。
    gl_Position = vec4(center, 0.0, 1.0);
    gl_PointSize = pointSize;
}
