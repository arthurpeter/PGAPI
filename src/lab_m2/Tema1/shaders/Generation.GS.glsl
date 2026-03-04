#version 330

layout(lines) in;
layout(triangle_strip, max_vertices = 85) out;

// Uniforme
uniform mat4 View, Projection, Model;
uniform vec3 control_p0, control_p1, control_p2, control_p3;
uniform int no_of_instances;
uniform int no_of_generated_points;
uniform float max_translate;
uniform float max_rotate;
uniform int type; // 0 = ROTATIE, 1 = TRANSLATIE

in int instance[2];

out vec3 fragPosition;
out vec3 fragNormal;
out vec2 text_coord;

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

            if (type == 0) { // ROTATIE
                p1_a = rotateY(p_base_a, step_curr * max_rotate);
                p1_b = rotateY(p_base_b, step_curr * max_rotate);
                p2_a = rotateY(p_base_a, step_next * max_rotate);
                p2_b = rotateY(p_base_b, step_next * max_rotate);
            } else { // TRANSLATIE
                p1_a = translateX(p_base_a, step_curr * max_translate);
                p1_b = translateX(p_base_b, step_curr * max_translate);
                p2_a = translateX(p_base_a, step_next * max_translate);
                p2_b = translateX(p_base_b, step_next * max_translate);
            }

            // Calcul Normala (Produs vectorial pe suprafata)
            vec3 v1 = normalize(p1_b - p1_a);
            vec3 v2 = normalize(p2_a - p1_a);
            vec3 normal = normalize(cross(v2, v1));
            vec3 w_normal = normalize(mat3(transpose(inverse(Model))) * normal);
            
            // 1a
            gl_Position = Projection * View * Model * vec4(p1_a, 1.0);
            fragPosition = vec3(Model * vec4(p1_a, 1.0));
            fragNormal = w_normal;
            text_coord = vec2(step_curr, t1);
            EmitVertex();

            // 2a
            gl_Position = Projection * View * Model * vec4(p2_a, 1.0);
            fragPosition = vec3(Model * vec4(p2_a, 1.0));
            fragNormal = w_normal;
            text_coord = vec2(step_next, t1);
            EmitVertex();

            // 1b
            gl_Position = Projection * View * Model * vec4(p1_b, 1.0);
            fragPosition = vec3(Model * vec4(p1_b, 1.0));
            fragNormal = w_normal;
            text_coord = vec2(step_curr, t2);
            EmitVertex();

            // 2b
            gl_Position = Projection * View * Model * vec4(p2_b, 1.0);
            fragPosition = vec3(Model * vec4(p2_b, 1.0));
            fragNormal = w_normal;
            text_coord = vec2(step_next, t2);
            EmitVertex();

            EndPrimitive();
        }
    }
}