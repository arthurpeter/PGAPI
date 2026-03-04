#version 330

// Input and output topologies
layout(triangles) in;
layout(triangle_strip, max_vertices = 170) out;

// Input
in vec2 g_texture_coord[];

// Uniform properties
uniform mat4 View;
uniform mat4 Projection;
uniform int instances;
// TODO(student): Declare other uniforms here

uniform float shrink;

// Output
out vec2 f_texture_coord;


void EmitPoint(vec3 pos, vec3 offset)
{
    gl_Position = Projection * View * vec4(pos + offset, 1.0);
    EmitVertex();
}


void main()
{
    vec3 p1 = gl_in[0].gl_Position.xyz;
    vec3 p2 = gl_in[1].gl_Position.xyz;
    vec3 p3 = gl_in[2].gl_Position.xyz;

    const vec3 INSTANCE_OFFSET = vec3(1.25, 0, 1.25);
    const int NR_COLS = 6;

    // TODO(student): Second, modify the points so that the
    // triangle shrinks relative to its center
    
    vec3 center = (p1 + p2 + p3) / 3.0;

    // Micșorează fiecare vârf spre centru
    vec3 sp1 = center + (p1 - center) * (1.0 - shrink);
    vec3 sp2 = center + (p2 - center) * (1.0 - shrink);
    vec3 sp3 = center + (p3 - center) * (1.0 - shrink);


    for (int i = 0; i <= instances; i++)
    {
        // TODO(student): First, modify the offset so that instances
        // are displayed on `NR_COLS` columns. Test your code by
        // changing the value of `NR_COLS`. No need to recompile.
        //vec3 offset = vec3(0, 0, 0);
        vec3 offset = vec3(float(i % NR_COLS) * INSTANCE_OFFSET.x,
                           0.0,
                           float(i / NR_COLS) * INSTANCE_OFFSET.z);

        f_texture_coord = g_texture_coord[0];
        EmitPoint(sp1, offset);

        f_texture_coord = g_texture_coord[1];
        EmitPoint(sp2, offset);

        f_texture_coord = g_texture_coord[2];
        EmitPoint(sp3, offset);

        EndPrimitive();
    }
}
