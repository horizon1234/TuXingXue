#version 330 core
in vec3 ink;
uniform bool dotPass, wire;
out vec4 fragColor;

void main()
{
    // gl_PointCoord 仅在绘点时有定义。裁掉方形的四角，留下一枚圆点。
    if (dotPass && distance(gl_PointCoord, vec2(0.5)) > 0.5)
        discard;
    fragColor = vec4(wire ? vec3(0.09, 0.28, 0.46) : ink, 1.0);
}
