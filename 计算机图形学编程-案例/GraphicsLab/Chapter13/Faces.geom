#version 330 core
layout(triangles) in;
layout(triangle_strip, max_vertices = 9) out;

in vec3 vertexNormal[];
out vec3 eyePosition, eyeNormal, tint;
uniform mat4 modelView, projection;
uniform int operation, interval;
uniform bool separate;
uniform float amount;

void sendPoint(vec3 p, vec3 n, vec3 color)
{
    // EmitVertex 后输出变量的值不再有保证，每个顶点都重新写全所有属性。
    vec4 eye = modelView * vec4(p, 1.0);
    gl_Position = projection * eye;
    eyePosition = eye.xyz;
    eyeNormal = normalize(mat3(modelView) * n);  // 当前模型只做旋转和等比缩放。
    tint = color;
    EmitVertex();
}

void main()
{
    // 实验 2。编号从零开始，提前返回会让整个输入图元没有任何输出。
    if (operation == 1 && gl_PrimitiveIDIn % interval == 0)
        return;

    vec3 a = gl_in[0].gl_Position.xyz;
    vec3 b = gl_in[1].gl_Position.xyz;
    vec3 c = gl_in[2].gl_Position.xyz;
    vec3 face = normalize(cross(b - a, c - a));
    if (operation == 2) {
        // 实验 3。三角形的三个侧面各有独立的法线和条带。
        vec3 peak = (a + b + c) / 3.0 + amount * face;
        for (int i = 0; i < 3; ++i) {
            vec3 p = gl_in[i].gl_Position.xyz;
            vec3 q = gl_in[(i + 1) % 3].gl_Position.xyz;
            vec3 n = normalize(cross(q - p, peak - p));
            vec3 base = vec3(0.99, 0.38, 0.18);
            sendPoint(p, n, base);
            sendPoint(q, n, base);
            sendPoint(peak, n, vec3(1.0, 0.87, 0.40));
            EndPrimitive();
        }
        return;
    }

    // 实验 1。共点使用相同顶点法线时保持连接，逐面使用面法线时会分离。
    for (int i = 0; i < 3; ++i) {
        vec3 p = gl_in[i].gl_Position.xyz;
        vec3 n = vertexNormal[i];
        if (operation == 0) {
            if (separate)
                n = face;
            p += amount * n;
        }
        sendPoint(p, n, vec3(0.12, 0.78, 0.88));
    }
    EndPrimitive();
}
