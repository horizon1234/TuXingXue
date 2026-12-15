#version 330 core

uniform sampler2D result;
in vec2 uv;
out vec4 fragColor;

void main()
{
    // 光线追踪在计算阶段已完成，这里只把结果送到 Qt 的离屏帧缓冲。
    fragColor = texture(result, uv);
}
