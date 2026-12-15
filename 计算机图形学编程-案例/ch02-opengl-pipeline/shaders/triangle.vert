#version 330 core

uniform float offset;

// gl_VertexID selects one of the three positions supplied to the shader.
const vec2 vertices[3] = vec2[3](
    vec2(-0.37, -0.40),
    vec2( 0.37, -0.40),
    vec2( 0.37,  0.40)
);

void main()
{
    vec2 position = vertices[gl_VertexID];
    gl_Position = vec4(position.x + offset, position.y, 0.0, 1.0);
}
