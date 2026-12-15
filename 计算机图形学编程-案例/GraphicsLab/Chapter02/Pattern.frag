#version 330 core

uniform float width;
uniform bool horizontal;
out vec4 fragColor;

void main()
{
    // gl_FragCoord 的原点在帧缓冲左下角，像素中心通常在半整数处。
    float coord = horizontal ? gl_FragCoord.y : gl_FragCoord.x;
    float i = floor(coord / width);
    float t = mod(i, 2.0);
    fragColor = vec4(mix(vec3(1.0, 0.68, 0.38), vec3(0.32, 0.89, 0.81), t), 1.0);
}
