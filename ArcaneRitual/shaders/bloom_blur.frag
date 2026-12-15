#version 330 core
in vec2 vUv;
uniform sampler2D uImage;
uniform vec4 uStep;
out vec4 fragmentColor;
void main()
{
    float weights[5] = float[](0.227027,0.1945946,0.1216216,0.054054,0.016216);
    vec3 color = texture(uImage,vUv).rgb*weights[0];
    for(int i=1;i<5;++i)
    {
        color += texture(uImage,vUv+uStep.xy*float(i)).rgb*weights[i];
        color += texture(uImage,vUv-uStep.xy*float(i)).rgb*weights[i];
    }
    fragmentColor = vec4(color,1.0);
}
