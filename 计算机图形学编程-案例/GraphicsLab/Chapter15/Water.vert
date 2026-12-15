#version 330 core

layout(location = 0) in vec3 position;
uniform mat4 camera;

out vec3 world;
out vec4 clip;

void main()
{
    // 平面顶点仍在 y = 0。把裁剪坐标也交给片段阶段，用于投影纹理查找。
    world = position * 40.0;
    clip = camera * vec4(world, 1.0);
    gl_Position = clip;
}
