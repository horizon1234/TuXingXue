#version 330 core
in vec3 eyePosition, eyeNormal, tint;
out vec4 fragColor;

void main()
{
    // 看向内壁时压暗材质，方便分辨被打开的三角形缺口。
    vec3 view = normalize(-eyePosition);
    vec3 light = normalize(vec3(-0.6, 0.9, 0.6));
    vec3 n = normalize(eyeNormal);
    float diffuse = max(dot(n, light), 0.0);
    float shine = pow(max(dot(n, normalize(light + view)), 0.0), 36.0);
    vec3 color = tint * (0.32 + 0.68 * diffuse) + 0.36 * shine;
    if (dot(n, view) < 0.0)
        color *= 0.55;
    fragColor = vec4(color, 1.0);
}
