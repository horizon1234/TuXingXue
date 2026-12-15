#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
uniform mat4 projection;
uniform mat4 modelView;
uniform float cut;
uniform vec2 planeDirection;

out vec3 local;
out vec3 eye;
out vec3 eyeNormal;

void main()
{
    local = position;
    eye = (modelView * vec4(position, 1.0)).xyz;
    // 本章只做旋转和等比缩放，片段阶段再将法线归一化。
    eyeNormal = mat3(modelView) * normal;
    gl_Position = projection * vec4(eye, 1.0);

    // 环心在视觉空间的 (0,0,-4)。当倾角为 0 时，保留区间就是 x ≤ cut。
    vec2 relative = eye.xz - vec2(0.0, -4.0);
    gl_ClipDistance[0] = cut - dot(planeDirection, relative);
}
