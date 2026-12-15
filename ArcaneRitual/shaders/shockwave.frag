#version 330 core
in vec2 vLocalPosition;
uniform vec4 uColor;
uniform float uProgress;
layout (location = 0) out vec4 fragmentColor;
layout (location = 1) out vec4 emissionColor;
void main()
{
    float radius = length(vLocalPosition)*2.0;
    float distanceToRing = (radius-uProgress)/0.018;
    float ring = exp(-distanceToRing*distanceToRing);
    float trail = exp(-pow((radius-uProgress+0.035)/0.06,2.0));
    float alpha = (ring+0.15*trail)*uColor.a*smoothstep(0.0,0.06,uProgress);
    if (alpha < 0.001) discard;
    fragmentColor = vec4(uColor.rgb,alpha);
    emissionColor = vec4(uColor.rgb*2.2,alpha);
}
