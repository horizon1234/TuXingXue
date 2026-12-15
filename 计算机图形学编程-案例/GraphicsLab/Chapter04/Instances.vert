#version 330 core

layout(location = 0) in vec3 position;
layout(location = 3) in vec3 shade;

uniform mat4 projection;
uniform int first;
uniform int rows;
uniform float seconds;
out vec3 vertexColor;

void main()
{
    // 普通绘制时 gl_InstanceID 为 0，first 由 CPU 逐次推进。
    // 实例化绘制时 first 固定为 0，GPU 为各个副本提供不同的 gl_InstanceID。
    int index = first + gl_InstanceID;
    int column = index % 6;
    int row = index / 6;
    vec2 center = vec2(float(column) - 2.5, float(rows - 1) * 0.5 - float(row));

    // 和第 3 章联系起来看，GLSL 按列构造矩阵，局部旋转后才移到网格位置。
    float angle = 0.85 * seconds + float(index) * 0.29;
    float c = cos(angle);
    float s = sin(angle);
    mat2 rotation = mat2(c, s, -s, c);
    vec3 p = 0.30 * position;
    p.xz = rotation * p.xz;
    p.yz = mat2(0.8, 0.6, -0.6, 0.8) * p.yz;
    gl_Position = projection * vec4(p + vec3(center, 0.0), 1.0);

    // 颜色只依赖行列号，两种提交路径应产生一致的像素。
    float t = float(column + row) / float(rows + 4);
    vertexColor = shade * mix(vec3(0.19, 0.91, 0.83), vec3(1.0, 0.61, 0.24), t);
}
