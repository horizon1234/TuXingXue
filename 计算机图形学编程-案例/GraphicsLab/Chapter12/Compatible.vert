#version 330 core
layout(location = 0) in vec3 point;
layout(location = 2) in vec2 uv;
uniform mat4 mvp;
uniform sampler2D heights;
uniform float amplitude;
out vec3 position;

void main()
{
    // 3.3 路径的曲面点由 CPU 算出。这里补上与 TES 相同的高度偏移。
    position = point;
    position.y += amplitude * textureLod(heights, uv, 0.0).r;
    gl_Position = mvp * vec4(position, 1.0);
}
