#version 330

layout(location = 0) in vec3 v_position;

uniform mat4 LightSpaceMatrix;
uniform mat4 Model;

void main()
{
    gl_Position = LightSpaceMatrix * Model * vec4(v_position, 1.0);
}