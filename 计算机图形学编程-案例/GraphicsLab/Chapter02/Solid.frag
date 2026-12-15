#version 330 core

out vec4 fragColor;

void main()
{
    // 所有通过测试的片段都写入相同的不透明橙色。
    fragColor = vec4(1.0, 0.68, 0.38, 1.0);
}
