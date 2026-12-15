#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
uniform mat4 model;
uniform mat4 camera;

out vec3 world;
out vec3 local;
out vec3 surfaceNormal;

void main()
{
    // 保留局部位置给浮球条纹，世界位置给池底着色。
    local = position;
    world = (model * vec4(position, 1.0)).xyz;
    surfaceNormal = mat3(model) * normal;
    gl_Position = camera * vec4(world, 1.0);
}
