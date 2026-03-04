#version 330

// Input
layout(location = 0) in vec3 v_position;
layout(location = 1) in vec3 v_normal;
layout(location = 2) in vec2 v_texture_coord;

// Uniform properties
uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;

// Output
out vec3 fragPosition;
out vec3 fragNormal;
out vec3 text_coord;


void main()
{
    vec4 world_pos = Model * vec4(v_position, 1.0);
    fragPosition = world_pos.xyz;
    fragNormal = normalize(mat3(transpose(inverse(Model))) * v_normal);
    text_coord = normalize(v_position);
    gl_Position = Projection * View * world_pos; 
}
