// 实验逐项引入相机、ADS、反射和折射。共同场景不变，便于比较结果。
uniform vec2 extent;
uniform int lesson, debugView, maxDepth;
uniform bool ortho, shadows, fresnel;
uniform float boxAngle, lampX, shininess, mirror, ior, absorption;

Hit closest(Ray ray)
{
    Hit hit = Hit(FAR, vec3(0), vec3(0), 0);
    sphere(ray, vec3(-0.64, 0.96, 0.18), 0.96, 1, vec3(0.09, 0.48, 0.74), hit);
    sphere(ray, vec3(1.06, 0.44, 0.95), 0.44, 2, vec3(0.06, 0.72, 0.58), hit);
    box(ray, vec3(0.98, 0.72, -0.79), 0.72, radians(boxAngle), hit);

    // 水平面 y=0。只比较正向交点，棋盘色由落点的 x、z 整数格决定。
    if (ray.dir.y < -1e-5) {
        float t = -ray.start.y / ray.dir.y;
        if (t > EPS && t < hit.t) {
            vec2 cell = floor((ray.start + t * ray.dir).xz * 1.45);
            float odd = mod(cell.x + cell.y, 2.0);
            vec3 tile = mix(vec3(0.085, 0.13, 0.21), vec3(0.68, 0.77, 0.9), odd);
            hit = Hit(t, vec3(0, 1, 0), tile, 4);
        }
    }
    return hit;
}

vec3 sky(vec3 dir)
{
    float up = smoothstep(0.0, 0.68, dir.y);
    vec3 horizon = mix(vec3(0.62, 0.8, 0.97), vec3(0.08, 0.24, 0.59), up);
    return horizon + vec3(1.0, 0.83, 0.55) * pow(max(dot(dir, normalize(vec3(-3, 5, 2))), 0.0), 28.0);
}

vec3 illuminate(Ray ray, Hit hit, vec3 point)
{
    vec3 delta = vec3(lampX, 5.4, 2.8) - point;
    vec3 L = normalize(delta);
    float diffuse = max(0.0, dot(hit.normal, L));
    vec3 ambient = 0.20 * hit.pigment;
    if (diffuse == 0.0)
        return ambient;

    // 阴影查询的终点是灯，灯后方的物体不能投影到当前点。
    if (shadows) {
        Ray towardLight = Ray(point + EPS * hit.normal, L);
        Hit blocker = closest(towardLight);
        if (blocker.t < length(delta) - EPS)
            return ambient;
    }
    vec3 R = reflect(-L, hit.normal);
    float specular = pow(max(dot(R, -ray.dir), 0.0), shininess);
    return ambient + 0.85 * diffuse * hit.pigment + vec3(0.58 * specular);
}

Ray cameraRay(vec2 pixel)
{
    vec3 eye = vec3(0, 2.05, 5.35);
    vec3 forward = normalize(vec3(0, 0.84, 0) - eye);
    vec3 right = vec3(1, 0, 0);
    vec3 up = cross(right, forward);
    vec2 panel = (2.0 * pixel - extent) / min(extent.x, extent.y);
    vec3 offset = 0.41 * (panel.x * right + panel.y * up);
    if (ortho)
        return Ray(eye + 5.35 * offset, forward);
    return Ray(eye, normalize(forward + offset));
}
