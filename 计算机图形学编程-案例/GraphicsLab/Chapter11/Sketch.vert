#version 330 core
layout(location = 0) in vec3 position;
layout(location = 3) in vec3 color;
uniform mat4 transform;
out vec3 ink;

void main()
{
    gl_Position = transform * vec4(position, 1.0);
    // 曲线上的白点比插值过程的彩色点更大。
    gl_PointSize = color.r > 0.99 && color.b > 0.99 ? 17.0 : 11.0;
    ink = color;
}
