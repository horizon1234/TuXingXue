#version 330 core
uniform samplerCube environment;
in vec3 direction;
out vec4 fragColor;

void main()
{
    // 硬件按方向的最大绝对分量选择面，再算面内坐标。
    fragColor = texture(environment, direction);
}
