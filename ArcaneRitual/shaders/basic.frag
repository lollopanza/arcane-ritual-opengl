#version 330 core

uniform vec4 uColor;
uniform float uEmission;
layout (location = 0) out vec4 fragmentColor;
layout (location = 1) out vec4 emissionColor;

void main()
{
    fragmentColor = uColor;
    emissionColor = vec4(uColor.rgb*uEmission,uColor.a);
}
