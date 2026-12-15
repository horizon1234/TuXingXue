#version 330 core

uniform float scale;
uniform float offset;
uniform bool isosceles;

const vec2 vertices[3] = vec2[3](
    vec2(-0.37, -0.40),
    vec2( 0.37, -0.40),
    vec2( 0.37,  0.40)
);

void main()
{
    // glDrawArrays 的 first 为 0，这里依次读取下标 0、1、2。
    vec2 p = vertices[gl_VertexID];
    if (isosceles && gl_VertexID == 2)
        p.x = 0.0;

    // 缩放之后再平移，避免平移距离受缩放倍数影响。
    p *= scale;
    p.x += offset;
    gl_Position = vec4(p, 0.0, 1.0);
    gl_PointSize = 10.0; // 仅在 GL_POINT 模式下可见。
}
