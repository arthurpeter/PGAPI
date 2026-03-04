#version 330

layout(lines) in;
layout(triangle_strip, max_vertices = 102) out;

// Uniforms
uniform mat4 LightSpaceMatrix; 
uniform mat4 Model;

uniform vec3 control_p0, control_p1, control_p2, control_p3;
uniform int no_of_instances;
uniform int no_of_generated_points;
uniform float max_translate;
uniform float max_rotate;
uniform int type; // 0 = ROTATION, 1 = TRANSLATION

flat in int instance[2];

vec3 rotateY(vec3 point, float u) {
    float x = point.x * cos(u) - point.z * sin(u);
    float z = point.x * sin(u) + point.z * cos(u);
    return vec3(x, point.y, z);
}

vec3 translateX(vec3 point, float t) {
    return vec3(point.x + t, point.y, point.z);
}

vec3 bezier(float t) {
    float u = 1.0 - t;
    return control_p0 * pow(u, 3.0) + 
           control_p1 * 3.0 * t * pow(u, 2.0) + 
           control_p2 * 3.0 * pow(t, 2.0) * u + 
           control_p3 * pow(t, 3.0);
}

void main() {
    if (instance[0] < no_of_instances - 1) {
        
        float step_curr = float(instance[0]) / float(no_of_instances - 1);
        float step_next = float(instance[0] + 1) / float(no_of_instances - 1);

        for (int i = 0; i < no_of_generated_points - 1; i++) {
            float t1 = float(i) / float(no_of_generated_points - 1);
            float t2 = float(i + 1) / float(no_of_generated_points - 1);

            vec3 p_base_a = bezier(t1);
            vec3 p_base_b = bezier(t2);

            vec3 p1_a, p1_b, p2_a, p2_b; 

            if (type == 0) { // ROTATION
                p1_a = rotateY(p_base_a, step_curr * max_rotate);
                p1_b = rotateY(p_base_b, step_curr * max_rotate);
                p2_a = rotateY(p_base_a, step_next * max_rotate);
                p2_b = rotateY(p_base_b, step_next * max_rotate);
            } else { // TRANSLATION
                p1_a = translateX(p_base_a, step_curr * max_translate);
                p1_b = translateX(p_base_b, step_curr * max_translate);
                p2_a = translateX(p_base_a, step_next * max_translate);
                p2_b = translateX(p_base_b, step_next * max_translate);
            }
            
            // 1a
            gl_Position = LightSpaceMatrix * Model * vec4(p1_a, 1.0);
            EmitVertex();

            // 2a
            gl_Position = LightSpaceMatrix * Model * vec4(p2_a, 1.0);
            EmitVertex();

            // 1b
            gl_Position = LightSpaceMatrix * Model * vec4(p1_b, 1.0);
            EmitVertex();

            // 2b
            gl_Position = LightSpaceMatrix * Model * vec4(p2_b, 1.0);
            EmitVertex();

            EndPrimitive();
        }
    }
}