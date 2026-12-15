#version 330 core

layout(location = 0) in vec3 position;
layout(location = 3) in vec3 shade;

uniform mat4 mvp;
uniform vec3 tint;
uniform int colorMode;
out vec3 vertexColor;

void main()
{
    gl_Position = mvp * vec4(position, 1.0);

    // 位置各分量从 [−1,1] 映射至 [0,1]，光栅器自动插值三个顶点的输出。
    if (colorMode == 0)
        vertexColor = 0.5 * position + 0.5;
    else if (colorMode == 1)
        vertexColor = tint * shade; // 一个面上的六条记录具有相同明暗
    else
        vertexColor = tint;         // uniform 在一次绘制期间保持不变
}
