#version 330 core

in vec3 vertexColor;
out vec4 fragColor;

void main()
{
    // 接收光栅化阶段插值后的颜色。实例化和普通绘制共用同一个片段着色器。
    fragColor = vec4(vertexColor, 1.0);
}
