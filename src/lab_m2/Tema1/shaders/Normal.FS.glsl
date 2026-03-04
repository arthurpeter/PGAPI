#version 330

in vec3 fragPosition;
in vec3 fragNormal;
in vec3 text_coord;

// Texturi
uniform samplerCube texture_cubemap;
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
uniform float mix_factor;  
uniform int is_room;

// Matrice Umbre
uniform mat4 lightSpaceMatrix;

layout(location = 0) out vec4 out_color;

// Functia de umbre
float ShadowCalculation(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir)
{
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
    if(projCoords.z > 1.0) return 0.0;
    float closestDepth = texture(shadowMap, projCoords.xy).r; 
    float currentDepth = projCoords.z;
    float bias = max(0.0005, 0.001 * (1.0 - abs(dot(normal, lightDir))));
    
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
    // 1. Culoare (Textura vs Solid)
    vec3 textureColor = texture(texture_cubemap, text_coord).xyz;
    vec3 color = mix(textureColor, object_color, mix_factor);

    // 2. Vectori
    vec3 L = normalize(light_position - fragPosition); 
    
    // Inversam normala daca e camera
    vec3 N = normalize(fragNormal); 
    if (is_room == 1) {
        N = normalize(-fragNormal); 
    }

    // 3. Spotlight
    vec3 lightDirNorm = normalize(light_direction);

    float theta = dot(-L, lightDirNorm);

    float spotFactor = smoothstep(spot_outer_cutoff, spot_cutoff, theta);

    vec3 diffuse = vec3(0.0);
    vec3 specular = vec3(0.0);
    vec3 ambient = 0.2 * color;

    if (spotFactor > 0.0)
    {
        float dist = length(light_position - fragPosition);
        float att = 0.0;
        if (light_radius > 0.01) {
            att = clamp(1.0 - dist / light_radius, 0.0, 1.0);
            att = att * att; 
        }

        float diff = max(dot(N, L), 0.0);
        diffuse = diff * light_color * color * att * spotFactor;

        specular = vec3(0.0); 
    }

    // 4. Umbre
    vec4 fragPosLightSpace = lightSpaceMatrix * vec4(fragPosition, 1.0);
    float shadow = ShadowCalculation(fragPosLightSpace, N, L);

    // 5. Combinare Finala
    vec3 lighting = ambient + (1.0 - shadow) * (diffuse + specular);
    
    out_color = vec4(lighting, 1.0);
}