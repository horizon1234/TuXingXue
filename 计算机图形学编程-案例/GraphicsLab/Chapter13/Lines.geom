#version 330 core
layout(triangles) in;
layout(line_strip, max_vertices = 2) out;

out vec3 eyePosition, eyeNormal, tint;
uniform mat4 modelView, projection;
uniform float amount;

void main()
{
    vec3 a = gl_in[0].gl_Position.xyz;
    vec3 b = gl_in[1].gl_Position.xyz;
    vec3 c = gl_in[2].gl_Position.xyz;
    vec3 center = (a + b + c) / 3.0;
    vec3 n = normalize(cross(b - a, c - a));

    // 起点是形心，终点沿面法线延伸。颜色区分线根和线梢。
    for (int i = 0; i < 2; ++i) {
        vec3 p = center + float(i) * amount * n;
        vec4 eye = modelView * vec4(p, 1.0);
        gl_Position = projection * eye;
        eyePosition = eye.xyz;
        eyeNormal = normalize(mat3(modelView) * n);
        tint = i == 0 ? vec3(0.14, 0.72, 0.98) : vec3(1.0, 0.80, 0.22);
        EmitVertex();
    }
    EndPrimitive();
}
