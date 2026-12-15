#version 330 core

in vec2 vLocalPosition;
uniform vec4 uFlameColor;
uniform float uTime;
uniform float uPhase;
layout (location = 0) out vec4 fragmentColor;
layout (location = 1) out vec4 emissionColor;

void main()
{
    float height = clamp(vLocalPosition.y, 0.0, 1.0);
    float core = (1.0 - smoothstep(0.05, 0.30, abs(vLocalPosition.x)))
               * (1.0 - smoothstep(0.15, 0.80, height));
    vec3 color = uFlameColor.rgb * mix(0.75, 1.0, height);
    color = mix(color, vec3(1.0, 0.96, 0.88), 0.75 * core);
    float pulse = 0.92 + 0.08 * sin(4.0 * uTime + uPhase);
    float alpha = uFlameColor.a * mix(0.95, 0.75, height);
    fragmentColor = vec4(clamp(color * pulse, 0.0, 1.0), alpha);
    emissionColor = vec4(color*pulse*1.4,alpha);
}
