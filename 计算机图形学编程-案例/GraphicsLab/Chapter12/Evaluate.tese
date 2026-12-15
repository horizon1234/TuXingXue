#version 400 core
layout(quads, equal_spacing, ccw) in;
uniform mat4 mvp;
uniform sampler2D heights;
uniform float amplitude;
out vec3 position;

vec4 weights(float t)
{
    float s = 1.0 - t;
    return vec4(s*s*s, 3.0*s*s*t, 3.0*s*t*t, t*t*t);
}

void main()
{
    // 固定功能细分器给出参数。每个样本都使用同一组 16 个控制点。
    vec4 u = weights(gl_TessCoord.x);
    vec4 v = weights(gl_TessCoord.y);
    position = vec3(0.0);
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 4; ++i)
            position += gl_in[j * 4 + i].gl_Position.xyz * (u[i] * v[j]);

    vec2 uv = position.xz * 0.5 + 0.5;
    position.y += amplitude * textureLod(heights, uv, 0.0).r;
    gl_Position = mvp * vec4(position, 1.0);
}
