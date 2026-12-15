#version 330 core

out vec4 fragColor;

void main()
{
    // gl_FragCoord is the fragment position in framebuffer pixels.
    float stripe = mod(floor(gl_FragCoord.x / 12.0), 2.0);
    vec3 color = mix(vec3(1.0, 0.68, 0.38), vec3(0.32, 0.89, 0.81), stripe);
    fragColor = vec4(color, 1.0);
}
