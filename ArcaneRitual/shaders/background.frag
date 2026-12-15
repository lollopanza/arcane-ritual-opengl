#version 330 core

in vec2 vWorldPosition;

uniform float uWorldHeight;
uniform float uTime;
layout (location = 0) out vec4 fragmentColor;
layout (location = 1) out vec4 emissionColor;

void main()
{
    // Equal world distances on X and Y keep the radial glow circular.
    vec2 p = vWorldPosition / uWorldHeight;
    float radiusSquared = dot(p, p);
    float radius = sqrt(radiusSquared);

    // Time is measured in seconds: neither speed nor amplitude depends on FPS.
    float pulse = 0.5 + 0.5 * sin(1.1 * uTime);
    float colorPhase = 0.5 + 0.5 * sin(0.35 * uTime);
    vec3 violet = mix(vec3(0.13, 0.035, 0.23),
                      vec3(0.22, 0.055, 0.30), colorPhase);
    vec3 shadow = vec3(0.008, 0.005, 0.018);

    // Gaussian falloff lights the future ritual center and darkens the edges.
    float glow = exp(-4.0 * radiusSquared) * (0.65 + 0.35 * pulse);
    vec3 color = mix(shadow, violet, glow);

    // Low-frequency waves add a gentle moving haze without textures or particles.
    float haze = 0.5 + 0.5 * sin(4.0 * p.x + 0.4 * uTime
                              + 1.5 * sin(3.0 * p.y - 0.25 * uTime));
    haze *= 0.5 + 0.5 * cos(5.0 * p.y - 0.3 * uTime);
    color += vec3(0.025, 0.012, 0.04) * haze * glow;
    color *= 1.0 - 0.5 * smoothstep(0.25, 1.0, radius);

    fragmentColor = vec4(color, 1.0);
    emissionColor = vec4(0.0,0.0,0.0,1.0);
}
