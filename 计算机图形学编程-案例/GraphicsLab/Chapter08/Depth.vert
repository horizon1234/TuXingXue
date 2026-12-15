#version 330 core

layout(location = 0) in vec3 position;
uniform mat4 model;
uniform mat4 lightVP;

void main()
{
    // 以灯为相机，当前顶点的光源裁剪坐标会决定它写到深度图的哪一格。
    gl_Position = lightVP * model * vec4(position, 1.0);
}
