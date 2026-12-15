#version 330 core
in vec3 point;
in vec3 worldNormal;
uniform vec3 eye;
uniform samplerCube environment;
uniform float polish;
out vec4 fragColor;

void main()
{
    // 从观察者朝表面入射，反射后再向远处查询背景。
    vec3 incident = normalize(point - eye);
    vec3 n = normalize(worldNormal);
    vec3 reflected = texture(environment, reflect(incident, n)).rgb;

    vec3 lamp = normalize(vec3(-1.0, 1.2, 0.6));
    vec3 matte = vec3(0.96, 0.37, 0.13) * (0.35 + 0.8 * max(dot(n, lamp), 0.0));
    fragColor = vec4(mix(matte, reflected, polish), 1.0);
}
