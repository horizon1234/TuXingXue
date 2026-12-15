#version 330 core

in vec2 smoothUV;
noperspective in vec2 screenUV;
uniform sampler2D imageUnit;
uniform bool affine;
out vec4 fragColor;

void main()
{
    // 默认 smooth 会考虑裁剪坐标 w。切换到 noperspective 即按屏幕距离直接插值。
    vec2 uv = affine ? screenUV : smoothUV;
    fragColor = texture(imageUnit, uv);
}
