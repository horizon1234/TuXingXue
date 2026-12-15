#version 330 core

in vec3 eyePosition;
in vec3 eyeNormal;
in vec3 vertexColor;
in vec2 uv;

uniform bool gouraud;
uniform bool useTexture;
uniform bool dyeHighlight;
uniform sampler2D tile;
uniform float tileCount;
out vec4 fragColor;

vec3 illuminate(vec3 position, vec3 normal, vec3 pigment, bool dye);

void main()
{
    if (gouraud) {
        // 左边已经在顶点阶段算出颜色，此处使用光栅器的插值结果。
        fragColor = vec4(vertexColor, 1.0);
        return;
    }

    // Phong 着色把 ADS 留到这里计算。插值后的法线由 illuminate 重新归一化。
    // 球面沿经度转一圈的弧长约是沿纬度从南到北的两倍。
    vec3 pigment = vec3(1.0);
    if (useTexture)
        pigment = texture(tile, uv * vec2(2.0, 1.0) * tileCount).rgb;
    fragColor = vec4(illuminate(eyePosition, eyeNormal, pigment, dyeHighlight), 1.0);
}
