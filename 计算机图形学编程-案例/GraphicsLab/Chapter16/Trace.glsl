// 组号和组内编号是两套不同的坐标，分别用底色与亮度表示。
vec3 tileColor(uvec2 group, uvec2 local)
{
    float t = float((group.x + 3u * group.y) % 7u) / 6.0;
    vec3 base = mix(vec3(0.14, 0.35, 0.95), vec3(0.12, 0.86, 0.67), t);
    vec3 gradient = vec3(0.25 + 0.75 * vec2(local) / 7.0, 0.46);
    if (debugView == 1)
        return gradient;
    if (debugView == 2)
        return base;
    return local.x == 0u || local.y == 0u ? vec3(0.075, 0.13, 0.23) : base * (0.55 + gradient.y * 0.5);
}

vec3 firstHit(Ray ray, Hit hit)
{
    if (hit.objectId == 0)
        return sky(ray.dir);
    if (debugView == 1)
        return 0.5 * hit.normal + 0.5;
    if (debugView == 2)
        return vec3(exp(-0.21 * hit.t));
    return hit.pigment;
}

// GLSL 不支持递归。这里显式保存尚未处理的支路，权重表示它对最终颜色的贡献。
// 深度最多为 5。深度优先时每一层最多多留一条兄弟光线，6 个位置已足够。
struct Path { Ray ray; vec3 weight; int depth; };

vec3 tracePixel(vec2 pixel)
{
    Ray primary = cameraRay(pixel);
    if (lesson == 1)
        return firstHit(primary, closest(primary));

    Path pending[6];
    pending[0] = Path(primary, vec3(1), 0);
    int count = 1;
    vec3 color = vec3(0);
    while (count > 0) {
        Path path = pending[--count];
        Ray ray = path.ray;
        Hit hit = closest(ray);
        if (hit.objectId == 0) {
            color += path.weight * sky(ray.dir);
            continue;
        }

        vec3 point = ray.start + hit.t * ray.dir;
        vec3 local = illuminate(ray, hit, point);
        if (hit.objectId == 4)
            local = mix(local, sky(ray.dir), smoothstep(9.0, 24.0, hit.t));

        // 实验 4 的两球互为反射对象。实验 5 只把蓝球改成玻璃。
        bool glass = lesson == 4 && hit.objectId == 1;
        bool polished = lesson == 3 && hit.objectId <= 2;
        if ((!glass && !polished) || path.depth >= min(maxDepth, 5)) {
            color += path.weight * local;
            continue;
        }

        bool entering = dot(ray.dir, hit.normal) < 0.0;
        vec3 N = entering ? hit.normal : -hit.normal;
        float reflected = mirror;
        if (glass) {
            // 离开时沿刚走过的玻璃内线段计算吸收，红色衰减最快。
            if (!entering)
                path.weight *= exp(-absorption * hit.t * vec3(1.0, 0.26, 0.08));
            float eta = entering ? 1.0 / ior : ior;
            vec3 transmitted = refract(ray.dir, N, eta);
            float r0 = (ior - 1.0) / (ior + 1.0);
            r0 *= r0;
            float grazing = pow(clamp(1.0 + dot(ray.dir, N), 0.0, 1.0), 5.0);
            reflected = fresnel ? r0 + (1.0 - r0) * grazing : 0.0;
            if (dot(transmitted, transmitted) < 1e-6) {
                reflected = 1.0;  // 全反射时 refract 返回零向量
            } else {
                Ray next = Ray(point - EPS * N, transmitted);
                pending[count++] = Path(next, path.weight * (1.0 - reflected), path.depth + 1);
            }
        } else {
            color += path.weight * (1.0 - reflected) * local;
        }
        if (reflected > 0.001) {
            Ray next = Ray(point + EPS * N, reflect(ray.dir, N));
            pending[count++] = Path(next, path.weight * reflected, path.depth + 1);
        }
    }
    // 最后统一做近似 sRGB 显示转换，避免在不同颜色空间中叠加支路。
    return pow(clamp(color, 0.0, 1.0), vec3(1.0 / 2.2));
}
