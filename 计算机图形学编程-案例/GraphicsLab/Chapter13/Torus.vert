#version 330 core
layout(location = 0) in vec3 point;
layout(location = 1) in vec3 normal;
out vec3 vertexNormal;

void main()
{
    // 这里有后续几何着色器，所以先把模型空间数据完整传过去。
    gl_Position = vec4(point, 1.0);
    vertexNormal = normal;
}
