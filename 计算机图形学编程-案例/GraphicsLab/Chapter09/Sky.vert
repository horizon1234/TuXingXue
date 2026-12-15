#version 330 core
layout(location = 0) in vec3 position;
uniform mat4 view;
uniform mat4 projection;
uniform float drift;
out vec3 direction;

void main()
{
    // 视图矩阵左上角的 3×3 部分只包含旋转，平移不改变天际线。
    // drift 默认值为零。勾选错误示范后，半边长 2 的盒子相对相机横移。
    direction = position;
    vec3 relative = position * 2.0 - vec3(drift, 0.0, 0.0);
    gl_Position = projection * vec4(mat3(view) * relative, 1.0);
}
