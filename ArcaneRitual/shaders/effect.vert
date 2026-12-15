#version 330 core
layout (location = 0) in vec2 aPosition;
uniform mat4 uProjection;
uniform mat4 uModel;
out vec2 vLocalPosition;
void main()
{
    vLocalPosition = aPosition;
    gl_Position = uProjection * uModel * vec4(aPosition, 0.0, 1.0);
}
