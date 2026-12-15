#version 330 core
in vec2 vUv;
uniform sampler2D uEmission;
out vec4 fragmentColor;
void main()
{
    vec3 emission = texture(uEmission,vUv).rgb;
    float brightness = max(emission.r,max(emission.g,emission.b));
    fragmentColor = vec4(emission*smoothstep(0.25,0.65,brightness),1.0);
}
