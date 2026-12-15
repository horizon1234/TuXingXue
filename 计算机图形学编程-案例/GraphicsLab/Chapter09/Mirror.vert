#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
uniform mat4 cameraVP;
uniform mat4 model;
out vec3 point;
out vec3 worldNormal;

void main()
{
    // 查询立方体贴图用世界方向。模型矩阵仅包含旋转，法线可直接乘它的 3×3 部分。
    vec4 world = model * vec4(position, 1.0);
    point = world.xyz;
    worldNormal = mat3(model) * normal;
    gl_Position = cameraVP * world;
}
