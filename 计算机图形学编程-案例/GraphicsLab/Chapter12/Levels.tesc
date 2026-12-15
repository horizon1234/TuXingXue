#version 400 core
layout(vertices = 16) out;
uniform mat4 mvp;
uniform vec2 viewport;
uniform float innerLevel, outerLevel, targetPixels;

vec2 screen(int corner)
{
    vec4 clip = mvp * gl_in[corner].gl_Position;
    return 0.5 * viewport * clip.xy / clip.w;
}

float edge(int a, int b)
{
    if (targetPixels <= 0.0)
        return outerLevel;
    // 两侧都只看共边端点和同一视口，反向计算也会得到相同级别。
    return clamp(ceil(distance(screen(a), screen(b)) / targetPixels), 2.0, 32.0);
}

void main()
{
    gl_out[gl_InvocationID].gl_Position = gl_in[gl_InvocationID].gl_Position;
    if (gl_InvocationID == 0) {
        // 四边形域的外层级顺序是 u=0、v=0、u=1、v=1。
        float left = edge(0, 12), bottom = edge(0, 3);
        float right = edge(3, 15), top = edge(12, 15);
        gl_TessLevelOuter[0] = left;
        gl_TessLevelOuter[1] = bottom;
        gl_TessLevelOuter[2] = right;
        gl_TessLevelOuter[3] = top;
        float detail = max(max(left, right), max(top, bottom));
        gl_TessLevelInner[0] = targetPixels > 0.0 ? detail : innerLevel;
        gl_TessLevelInner[1] = targetPixels > 0.0 ? detail : innerLevel;
    }
}
