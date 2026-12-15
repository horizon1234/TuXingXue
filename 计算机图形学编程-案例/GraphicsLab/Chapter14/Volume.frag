#version 330 core

in vec3 local;
in vec3 eye;
in vec3 eyeNormal;
out vec4 fragColor;
uniform sampler3D field;
uniform int lesson;
uniform int pattern;
uniform float shift;
uniform float power;
uniform int layers;
uniform float threshold;
uniform bool sky;
uniform float time;
uniform float aspect;

float turbulence(vec3 p)
{
    // 每次频率翻倍、权重减半。除以总权重，让层数变化时输出仍在 [0,1]。
    float sum = 0.0;
    float weight = 1.0;
    float total = 0.0;
    for (int i = 0; i < layers; ++i) {
        sum += weight * texture(field, p).r;
        total += weight;
        p *= 2.0;
        weight *= 0.5;
    }
    return sum / total;
}

vec3 solidMaterial()
{
    if (lesson == 3) {
        // 物体的局部坐标随模型一起旋转，因此体纹理贴在了物体上。
        vec3 samplePoint = 0.5 * local + vec3(0.5, 0.5, 0.5 + shift);
        vec3 texel = texture(field, samplePoint).rgb;
        if (pattern == 2)
            return vec3(texel.r);
        float value = pattern == 0 ? texel.g : texel.b;
        return mix(vec3(0.14, 0.37, 0.78), vec3(1.0, 0.79, 0.32), value);
    }

    float noiseValue = turbulence(0.045 * local) - 0.5;
    if (pattern == 0) {
        // 大理石以斜平面为基底，压窄正弦波峰得到深色石纹。
        float phase = 9.0 * (local.x + 0.48 * local.y + power * noiseValue);
        float veins = pow(0.5 + 0.5 * sin(phase), 4.0);
        return mix(vec3(0.9, 0.98, 0.94), vec3(0.04, 0.32, 0.39), veins);
    }
    // 年轮从树干的局部 Z 轴向外扩散，径向距离决定条纹。
    float rings = sin(62.0 * (length(local.xy) + 0.12 * power * noiseValue));
    return mix(vec3(0.36, 0.12, 0.05), vec3(1.0, 0.72, 0.36), 0.5 + 0.5 * rings);
}

void main()
{
    if (sky) {
        // 一张连续变化的二维切片。第三坐标推进时，云形也在改变。
        vec3 p = vec3(0.058 * local.xy * vec2(aspect, 1.0), 0.012 * time);
        float cover = smoothstep(threshold - 0.1, threshold + 0.1, turbulence(p));
        vec3 blue = mix(vec3(0.65, 0.9, 1.0), vec3(0.06, 0.28, 0.7), 0.5 + 0.5 * local.y);
        fragColor = vec4(mix(blue, vec3(1.0), cover), 1.0);
        return;
    }

    vec3 base;
    if (lesson == 5) {
        float density = turbulence(local * 0.095);
        if (density < threshold)
            discard;
        // 刚好超过阈值的区域留下一圈暖色轮廓，突出溶解边缘。
        base = density < threshold + 0.035 ? vec3(1.0, 0.5, 0.08) : vec3(0.19, 0.92, 0.87);
    } else {
        base = solidMaterial();
    }

    vec3 normal = normalize(gl_FrontFacing ? eyeNormal : -eyeNormal);
    vec3 light = normalize(vec3(-0.4, 0.65, 0.7));
    float highlight = max(dot(normal, normalize(light - normalize(eye))), 0.0);
    vec3 color = base * (0.35 + 0.65 * max(dot(normal, light), 0.0));
    fragColor = vec4(color + 0.24 * pow(highlight, 38.0), 1.0);
}
