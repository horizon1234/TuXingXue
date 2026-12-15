#version 330 core

// 这些编号与 Core/Mesh.cpp 的交错顶点布局一致。
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
uniform mat4 mvp;
uniform mat3 normalMatrix;
uniform float separation;
out vec3 worldNormal;
out vec2 texCoord;

void main()
{
    // 晶体的每个三角形有三个相同的面法线，所以平移后每一片仍保持原形。
    vec3 displaced = position + normal * separation;
    gl_Position = mvp * vec4(displaced, 1.0);
    worldNormal = normalMatrix * normal;
    texCoord = uv;
}
