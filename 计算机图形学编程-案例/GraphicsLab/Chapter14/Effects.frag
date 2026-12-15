#version 330 core

in vec3 local;
in vec3 eye;
in vec3 eyeNormal;
out vec4 fragColor;

uniform int lesson;
uniform vec3 tint;
uniform float opacity;
uniform bool fogEnabled;
uniform vec3 haze;
uniform float fogStart;
uniform float fogEnd;

void main()
{
    if (lesson == 1) {
        // 从四边形裁出圆片。细边便于观察先后绘制顺序。
        float radius = length(local.xy);
        if (radius > 1.0)
            discard;
        fragColor = vec4(radius > 0.98 ? vec3(1.0) : tint, opacity);
        return;
    }

    vec3 normal = normalize(gl_FrontFacing ? eyeNormal : -eyeNormal);
    vec3 light = normalize(vec3(-0.5, 0.8, 0.7));
    vec3 halfVector = normalize(light - normalize(eye));
    vec3 base = gl_FrontFacing ? tint : vec3(1.0, 0.58, 0.18);
    vec3 color = base * (0.23 + 0.77 * max(dot(light, normal), 0.0));
    color += 0.5 * pow(max(dot(normal, halfVector), 0.0), 38.0);

    if (lesson == 0 && fogEnabled) {
        // 距离取自视觉空间。在投影除法之后度量会失去正确的距离比例。
        float d = length(eye);
        float fog = clamp((d - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
        color = mix(color, haze, fog);
    }
    fragColor = vec4(color, 1.0);
}
