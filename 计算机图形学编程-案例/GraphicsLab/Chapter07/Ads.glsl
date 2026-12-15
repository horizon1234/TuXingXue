#version 330 core

// 整个函数的几何量都在视觉空间。固定白色光源，ka、kd、ks 为材质的 RGB 反射系数。
uniform vec3 ka, kd, ks;
uniform vec3 weights;       // x、y、z 分别是 A、D、S 开关。
uniform float shininess;
uniform bool blinn;
uniform float exponentScale;

uniform int lightKind;     // 0 定向光，1 位置光，2 聚光灯。
uniform vec3 lampPosition;
uniform vec3 towardLamp;   // 从物体中心指向光源的单位向量。
uniform float quadratic;
uniform float cutoffCos;

// 点光根据距离衰减，聚光还要考虑表面点离光轴的夹角。
float intensity(vec3 L, float distanceSquared)
{
    if (lightKind == 0)
        return 1.0;

    float attenuation = 1.0 / (1.0 + quadratic * distanceSquared);
    if (lightKind == 2) {
        // -L 指向表面，-towardLamp 是从灯指向场景原点的光轴。
        float alignment = dot(-L, -towardLamp);
        if (alignment < cutoffCos)
            return 0.0;
        attenuation *= pow(max(alignment, 0.0), 8.0);
    }
    return attenuation;
}

float highlight(vec3 N, vec3 L, vec3 V)
{
    if (blinn) {
        // 光向量与视向量几乎相反时，二者的和不能可靠地归一化。
        if (dot(L + V, L + V) < 1e-8)
            return 0.0;
        vec3 H = normalize(L + V);
        return pow(max(dot(N, H), 0.0), shininess * exponentScale);
    }
    // reflect 要求入射方向。L 从表面指向光源，所以这里传入 -L。
    vec3 R = reflect(-L, N);
    return pow(max(dot(R, V), 0.0), shininess);
}

vec3 illuminate(vec3 position, vec3 normal, vec3 pigment, bool dye)
{
    vec3 N = normalize(normal);
    vec3 V = normalize(-position);   // 相机位于视觉空间原点。
    vec3 delta = lampPosition - position;
    vec3 L = lightKind == 0 ? towardLamp : normalize(delta);
    vec3 ambient = 0.60 * ka * weights.x;
    float cosine = max(dot(N, L), 0.0);
    if (cosine <= 0.0)
        return pigment * ambient;   // 光源位于切平面背侧，禁止产生镜面高光。

    float light = intensity(L, dot(delta, delta));
    vec3 diffuse = light * kd * cosine * weights.y;
    vec3 specular = light * ks * highlight(N, L, V) * weights.z;
    if (dye)
        specular *= pigment;
    return pigment * (ambient + diffuse) + specular;
}
