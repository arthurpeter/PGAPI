#version 430

in vec2 tex_coord;
in vec4 frag_color;

uniform sampler2D sprite_texture;

layout(location = 0) out vec4 out_color;

void main()
{
    vec4 tex = texture(sprite_texture, tex_coord);
    
    out_color = tex * frag_color;
    
    if (out_color.a < 0.1) discard;
}