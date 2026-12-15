#version 330 core

uniform sampler2D depthMap;
in vec2 uv;
out vec4 fragColor;

void main()
{
    // 近处亮、远处暗。提高对比度，深度图自身的数值保持原样。
    float d = texture(depthMap, uv).r;
    float value = clamp(1.5 - 2.0 * d, 0.0, 1.0);
    fragColor = vec4(vec3(value), 1.0);
}
