#version 330 core

layout(location = 0) in vec3 position;
out vec2 uv;

void main()
{
    // 四边形恰好覆盖视口。从裁剪空间的 [-1,1] 映射到采样范围 [0,1]。
    gl_Position = vec4(position, 1.0);
    uv = position.xy * 0.5 + 0.5;
}
