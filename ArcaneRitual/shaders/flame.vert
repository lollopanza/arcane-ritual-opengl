#version 330 core

layout (location = 0) in vec2 aPosition;
uniform mat4 uProjection;
uniform mat4 uModel;
uniform float uTime;
uniform float uPhase;
out vec2 vLocalPosition;

void main()
{
    vLocalPosition = aPosition;
    float height = clamp(aPosition.y, 0.0, 1.0);
    vec2 position = aPosition;
    position.x *= 1.0 + 0.04 * sin(3.1 * uTime + uPhase);
    position.y *= 1.0 + 0.06 * sin(2.7 * uTime + uPhase);
    // Bend increases towards the tip; the wick at (0, 0) stays fixed.
    position.x += 0.07 * height * height * sin(2.4 * uTime + uPhase);
    gl_Position = uProjection * uModel * vec4(position, 0.0, 1.0);
}
