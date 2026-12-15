#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
uniform mat4 model;
uniform mat4 lightVP;
uniform mat4 cameraVP;
out vec3 point;
out vec3 worldNormal;
out vec4 fromLight;

void main()
{
    // 同一个世界点参与两次变换。屏幕位置由相机决定，查表位置由灯决定。
    vec4 world = model * vec4(position, 1.0);
    point = world.xyz;
    worldNormal = mat3(transpose(inverse(model))) * normal;
    fromLight = lightVP * world;
    gl_Position = cameraVP * world;
}
