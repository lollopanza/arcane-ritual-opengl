#version 330 core
in vec2 vLocalPosition;
uniform vec4 uColor;
uniform float uTime;
uniform float uPhase;
uniform float uDissolve;
layout (location = 0) out vec4 fragmentColor;
layout (location = 1) out vec4 emissionColor;

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1,311.7))) * 43758.5453); }
float noise(vec2 p)
{
    vec2 cell = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(cell),hash(cell+vec2(1,0)),f.x),
               mix(hash(cell+vec2(0,1)),hash(cell+vec2(1,1)),f.x),f.y);
}
void main()
{
    float mist = 0.5 + 0.5 * sin(13.0*vLocalPosition.y - 2.4*uTime + uPhase);
    float rim = pow(clamp(2.0*abs(vLocalPosition.x),0.0,1.0),3.0);
    float n = noise(vLocalPosition*13.0 + vec2(uPhase));
    float threshold = uDissolve * 1.25 - 0.125;
    float mask = 1.0 - smoothstep(n-0.06,n+0.06,threshold);
    if (mask < 0.01) discard;
    float edge = exp(-35.0*abs(n-threshold)) * step(0.001,uDissolve);
    vec3 color = mix(uColor.rgb,vec3(0.35,0.95,1.0),0.20*mist+0.25*rim);
    color += vec3(0.8,0.6,0.25)*edge;
    float alpha = uColor.a * (0.78 + 0.12*mist) * mask;
    fragmentColor = vec4(color,alpha);
    emissionColor = vec4(color*(0.30+0.55*rim+1.5*edge),alpha);
}
