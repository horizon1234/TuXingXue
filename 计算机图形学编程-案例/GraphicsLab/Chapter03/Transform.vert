#version 330 core

layout(location = 0) in vec3 position;
layout(location = 3) in vec3 partColor;
uniform mat4 transform;
uniform vec3 tint;
out vec3 color;

void main()
{
    // CPU 已按 P · V · M 的顺序合并矩阵。这里的 w = 1 让平移作用于顶点。
    gl_Position = transform * vec4(position, 1.0);
    color = partColor * tint;
}
