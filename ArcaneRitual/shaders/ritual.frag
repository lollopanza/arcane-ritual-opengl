#version 330 core
in vec2 vLocalPosition;
uniform vec4 uColor;
uniform float uTime;
uniform float uProgress;
layout (location = 0) out vec4 fragmentColor;
layout (location = 1) out vec4 emissionColor;
void main()
{
    float radius = length(vLocalPosition);
    float angle = atan(vLocalPosition.y,vLocalPosition.x);
    float sweep = pow(0.5+0.5*cos(angle-1.5*uTime),18.0);
    float flow = pow(0.5+0.5*sin(25.0*radius-4.0*uTime),4.0);
    float energy = 0.6 + 0.5*uProgress + (0.12+0.6*uProgress)*(0.7*sweep+0.3*flow);
    vec3 color = mix(uColor.rgb,vec3(0.35,0.90,1.0),0.35*sweep*uProgress)*energy;
    fragmentColor = vec4(color,uColor.a);
    emissionColor = vec4(color*(0.12+1.1*uProgress+0.5*sweep*uProgress),uColor.a);
}
