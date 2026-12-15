#version 330 core

layout (location = 0) in vec2 aPosition;

uniform mat4 uInverseProjection;
out vec2 vWorldPosition;

void main()
{
    // The quad spans [-1, 1] on both axes and always covers the viewport.
    gl_Position = vec4(aPosition, 0.0, 1.0);
    // Orthographic projection is affine (w = 1). Recover world coordinates
    // so the background and objects use the same center and spatial scale.
    vWorldPosition = (uInverseProjection * gl_Position).xy;
}
