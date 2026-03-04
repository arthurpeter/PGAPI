#version 430

layout(location = 0) in vec3 v_position;

uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;
uniform float deltaTime;
uniform float time_elapsed; 

struct Particle
{
    vec4 position;
    vec4 speed;
    vec4 color;
};

layout(std430, binding = 0) buffer particles {
    Particle data[];
};

float rand(vec2 co) {
    return fract(sin(dot(co.xy, vec2(12.9898, 78.233))) * 43758.5453);
}

vec3 randomSphereDir(int id) {
    float u = rand(vec2(float(id), time_elapsed));
    float v = rand(vec2(float(id) + 100.0, time_elapsed));
    float theta = 2.0 * 3.14159 * u;
    float phi = acos(2.0 * v - 1.0);
    
    float x = sin(phi) * cos(theta);
    float y = sin(phi) * sin(theta);
    float z = cos(phi);
    return normalize(vec3(x, y, z));
}

out vec4 geom_color;
out float geom_life;

void main()
{
    int id = gl_VertexID;
    
    vec3 pos = data[id].position.xyz;
    float state = data[id].position.w;
    
    vec3 spd = data[id].speed.xyz;
    float life = data[id].speed.w;
    
    vec4 colData = data[id].color;

    float MAX_EXPLOSION_TIME = 6.0;
    float PAUSE_TIME = 1.0;

    life -= deltaTime;

    vec4 outputColor = vec4(colData.rgb, 1.0);

    if (state == 0.0) {
        pos += spd * deltaTime;
        spd += vec3(0, -0.9, 0) * deltaTime;
        
        outputColor.a = 1.0;

        if (spd.y <= 0.2) {
            state = 1.0;
            
            float rndLife = 2.0 + rand(vec2(sin(id * time_elapsed), time_elapsed)) * 4.0;
            
            life = rndLife;
            colData.w = rndLife;
            
            float r = rand(vec2(time_elapsed, 0.1));
            float g = rand(vec2(time_elapsed, 0.2));
            float b = rand(vec2(time_elapsed, 0.3));
            colData.rgb = vec3(r, g, b);

            vec3 dir = randomSphereDir(id);
            float power = 0.5 + rand(vec2(id, 0)) * 1.5; 
            spd = dir * power;
        }
    } 

    else if (state == 1.0) {
        pos += spd * deltaTime;
        spd += vec3(0, -0.3, 0) * deltaTime; 
        spd *= 0.99;
        
        float initialLife = colData.w;
        float alpha = clamp(life / initialLife, 0.0, 1.0);
        
        outputColor = vec4(colData.rgb, pow(alpha, 0.5));

        if (life <= 0.0) {
            state = 2.0;
            
            float waitTime = (MAX_EXPLOSION_TIME - initialLife) + PAUSE_TIME;
            life = waitTime;
            
            pos = vec3(0, -10.0, 0);
        }
    }

    else if (state == 2.0) {
        outputColor = vec4(0);
        
        if (life <= 0.0) {
            state = 0.0;
            pos = vec3(0.0, -0.95, 0.0);
            spd = vec3(0.0, 1.6, 0.0);
            life = 10.0;
        }
    }
    
    if (life < -10.0) { state = 2.0; life = 0.1; }

    data[id].position = vec4(pos, state);
    data[id].speed = vec4(spd, life);
    data[id].color = colData;

    geom_color = outputColor;
    geom_life = life;
    
    gl_Position = Projection * View * Model * vec4(pos, 1.0);
}