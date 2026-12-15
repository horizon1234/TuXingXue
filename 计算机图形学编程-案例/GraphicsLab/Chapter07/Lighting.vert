#version 330 core

// 与第 6 章复用同一顶点布局。法线只乘逆转置矩阵，不参与透视投影。
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 texCoord;

uniform mat4 modelView;
uniform mat3 normalMatrix;
uniform mat4 projection;
uniform bool gouraud;

out vec3 eyePosition;
out vec3 eyeNormal;
out vec3 vertexColor;
out vec2 uv;

// 函数实现见 Ads.glsl。Gouraud 实验不需要纹理，白色代表保留材质原色。
vec3 illuminate(vec3 position, vec3 normal, vec3 pigment, bool dye);

void main()
{
    eyePosition = (modelView * vec4(position, 1.0)).xyz;
    eyeNormal = normalMatrix * normal;
    uv = texCoord;
    vertexColor = gouraud ? illuminate(eyePosition, eyeNormal, vec3(1.0), false) : vec3(0.0);
    gl_Position = projection * vec4(eyePosition, 1.0);
}
