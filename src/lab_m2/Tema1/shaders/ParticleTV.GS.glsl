#version 430

layout(points) in;
layout(triangle_strip, max_vertices = 4) out;

in vec4 geom_color[];
in float geom_life[];

out vec2 tex_coord;
out vec4 frag_color;

uniform mat4 Projection;

void main()
{
    // Daca particula e moarta, nu o desenam
    if (geom_life[0] <= 0.0) return;

    vec4 pos = gl_in[0].gl_Position;
    float size = 0.05;

    // Construim quad-ul
    gl_Position = pos + vec4(-size, -size, 0.0, 0.0);
    tex_coord = vec2(0, 0);
    frag_color = geom_color[0];
    EmitVertex();

    gl_Position = pos + vec4( size, -size, 0.0, 0.0);
    tex_coord = vec2(1, 0);
    frag_color = geom_color[0];
    EmitVertex();

    gl_Position = pos + vec4(-size,  size, 0.0, 0.0);
    tex_coord = vec2(0, 1);
    frag_color = geom_color[0];
    EmitVertex();

    gl_Position = pos + vec4( size,  size, 0.0, 0.0);
    tex_coord = vec2(1, 1);
    frag_color = geom_color[0];
    EmitVertex();

    EndPrimitive();
}