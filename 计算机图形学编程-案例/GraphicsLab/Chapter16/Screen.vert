#version 330 core

out vec2 uv;

void main()
{
    // 裁剪空间中的大三角形覆盖整个视口，可见部分的 UV 恰好在 0 到 1 之间。
    const vec2 coords[3] = vec2[3](vec2(0, 0), vec2(2, 0), vec2(0, 2));
    uv = coords[gl_VertexID];
    gl_Position = vec4(uv * 2.0 - 1.0, 0.0, 1.0);
}
