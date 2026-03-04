#version 330

in vec3 fragPosition;
in vec3 fragNormal;
in vec2 text_coord;

// Texturi
uniform sampler2D texture_fireworks;
uniform sampler2D shadowMap;

// Lumini
uniform vec3 light_position;
uniform vec3 light_color;
uniform float light_radius;
uniform vec3 light_direction; 
uniform float spot_cutoff;
uniform float spot_outer_cutoff;

// Material
uniform vec3 object_color; 
uniform vec3 camera_position;

// Matrice Umbre
uniform mat4 lightSpaceMatrix;

layout(location = 0) out vec4 out_color;

float ShadowCalculation(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir)
{
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
    if(projCoords.z > 1.0) return 0.0;
    float closestDepth = texture(shadowMap, projCoords.xy).r; 
    float currentDepth = projCoords.z;
    float bias = max(0.002 * (1.0 - dot(normal, lightDir)), 0.0002);
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for(int x = -1; x <= 1; ++x) {
        for(int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r; 
            shadow += currentDepth - bias > pcfDepth ? 1.0 : 0.0;        
        }    
    }
    shadow /= 9.0;
    return shadow;
}

void main()
{
    vec3 fireColor = texture(texture_fireworks, text_coord).rgb;
    
    vec3 screenBase = object_color + fireColor; 

    vec3 N = normalize(fragNormal);
    vec3 L = normalize(light_position - fragPosition);
    vec3 V = normalize(camera_position - fragPosition);
    
    float theta = dot(-L, normalize(light_direction));
    float spotFactor = smoothstep(spot_outer_cutoff, spot_cutoff, theta);

    vec3 specular = vec3(0.0);
    
    if (spotFactor > 0.0)
    {
        float dist = length(light_position - fragPosition);
        float att = 0.0;
        if (light_radius > 0.01) {
            att = clamp(1.0 - dist / light_radius, 0.0, 1.0);
            att = att * att; 
        }

        vec3 H = normalize(L + V);
        float spec = pow(max(dot(N, H), 0.0), 64.0);
        
        specular = light_color * spec * att * spotFactor;
    }

    vec4 fragPosLS = lightSpaceMatrix * vec4(fragPosition, 1.0);
    float shadow = ShadowCalculation(fragPosLS, N, L);
    
    vec3 finalColor = screenBase + (1.0 - shadow) * specular;

    out_color = vec4(finalColor, 1.0);
}