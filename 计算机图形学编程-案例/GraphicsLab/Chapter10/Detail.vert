#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
uniform mat4 model;
uniform mat4 camera;
uniform sampler2D surfaceMap;
uniform int mode;
uniform float amplitude;
out vec2 texCoord;
out vec3 worldPoint;
out vec3 baseNormal;

void main()
{
    vec3 p = position;
    if (mode == 2) {
        // 高度 0.5 位于原平面。沿法线移动顶点，保持齐次点的 w = 1。
        float height = textureLod(surfaceMap, uv, 0.0).a;
        p += normal * (height - 0.5) * amplitude;
    }
    texCoord = uv;
    baseNormal = mat3(model) * normal;  // 模型变换只含旋转。
    worldPoint = (model * vec4(p, 1.0)).xyz;
    gl_Position = camera * vec4(worldPoint, 1.0);
}
