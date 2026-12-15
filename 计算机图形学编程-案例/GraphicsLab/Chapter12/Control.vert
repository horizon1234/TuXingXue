#version 400 core
layout(location = 0) in vec3 control;
uniform int tiles;

void main()
{
    // 实例编号沿行展开。不同补丁共享同一张高度图中的相邻区域。
    vec2 tile = vec2(gl_InstanceID % tiles, gl_InstanceID / tiles);
    vec2 uv = (tile + control.xz * 0.5 + 0.5) / float(tiles);
    // 保留模型坐标，投影要等到 TES 生成曲面点之后才能完成。
    gl_Position = vec4(uv.x * 2.0 - 1.0, control.y, uv.y * 2.0 - 1.0, 1.0);
}
