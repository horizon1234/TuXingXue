// 两种入口复用这些函数。所有方向均已单位化，t 与世界空间距离同量纲。
const float EPS = 0.001;
const float FAR = 1000.0;
struct Ray { vec3 start; vec3 dir; };
struct Hit {
    float t;
    vec3 normal;     // 总是从物体向外，进入或离开由入射方向判断
    vec3 pigment;
    int objectId;
};

void sphere(Ray ray, vec3 center, float radius, int id, vec3 color, inout Hit hit)
{
    // 展开 |O + tD - C|² = r²，得到 t² + 2bt + c = 0。
    vec3 oc = ray.start - center;
    float b = dot(oc, ray.dir);
    float c = dot(oc, oc) - radius * radius;
    float discriminant = b * b - c;
    if (discriminant < 0.0)
        return;

    float root = sqrt(discriminant);
    float t = -b - root;
    if (t <= EPS)
        t = -b + root;  // 从球内出发时要找出口。忽略远根会让玻璃像个黑洞。
    if (t > EPS && t < hit.t)
        hit = Hit(t, normalize(oc + t * ray.dir), color, id);
}

// 每个轴的两个平行面限制一个 t 区间。区间不相交便可以提前排除该方块。
void box(Ray ray, vec3 center, float halfWidth, float angle, inout Hit hit)
{
    float c = cos(angle), s = sin(angle);
    mat3 rotation = mat3(c, 0, -s, 0, 1, 0, s, 0, c);
    // 只旋转和平移光线，物体在局部空间中仍与三个坐标轴对齐。
    vec3 p = transpose(rotation) * (ray.start - center);
    vec3 d = transpose(rotation) * ray.dir;
    float enter = -FAR, leave = FAR;
    for (int axis = 0; axis < 3; ++axis) {
        if (abs(d[axis]) < 1e-6) {
            if (abs(p[axis]) > halfWidth)
                return;
            continue;
        }
        float a = (-halfWidth - p[axis]) / d[axis];
        float b = ( halfWidth - p[axis]) / d[axis];
        enter = max(enter, min(a, b));
        leave = min(leave, max(a, b));
    }
    float t = enter > EPS ? enter : leave;
    if (enter > leave || t <= EPS || t >= hit.t)
        return;

    // 最大绝对坐标对应命中面。另两轴给出该面的局部纹理坐标。
    vec3 q = (p + t * d) / halfWidth;
    vec3 normal = vec3(0.0);
    int axis = abs(q.x) > abs(q.y) ? 0 : 1;
    if (abs(q.z) > abs(q[axis]))
        axis = 2;
    normal[axis] = sign(q[axis]);
    vec2 uv = axis == 0 ? q.zy : (axis == 1 ? q.xz : q.xy);
    float edge = smoothstep(0.91, 0.96, max(abs(uv.x), abs(uv.y)));
    vec3 paint = mix(vec3(0.98, 0.23, 0.054), vec3(1.0, 0.62, 0.18), edge);
    hit = Hit(t, rotation * normal, paint, 3);
}
