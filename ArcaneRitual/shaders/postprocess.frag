#version 330 core
in vec2 vUv;
uniform sampler2D uScene;
uniform sampler2D uBloom;
uniform float uBloomStrength;
uniform float uDamage;
out vec4 fragmentColor;
void main()
{
    vec3 base = texture(uScene,vUv).rgb;
    vec3 bloom = texture(uBloom,vUv).rgb*uBloomStrength;
    vec3 color = (base+bloom)/(vec3(1.0)+0.18*bloom);
    float vignette = smoothstep(0.25,1.15,length((vUv*2.0-1.0)*0.9));
    color = mix(color,vec3(0.70,0.015,0.075),0.55*uDamage*vignette);
    fragmentColor = vec4(color,1.0);
}
