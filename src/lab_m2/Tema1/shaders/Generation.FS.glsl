#version 330

in vec3 fragPosition;
in vec3 fragNormal;
in vec2 text_coord; // Vec2 specific generării

// Texturi
uniform sampler2D shadowMap;

uniform sampler2D diffuseTexture;
uniform int has_texture;

// Lumini
uniform vec3 light_position;
uniform vec3 light_color;
uniform float light_radius;
uniform vec3 light_direction; 
uniform float spot_cutoff;
uniform float spot_outer_cutoff;

// Material
uniform vec3 object_color;

// Matrice Umbre
uniform mat4 lightSpaceMatrix;

layout(location = 0) out vec4 out_color;

float ShadowCalculation(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir)
{
    // 1. Transformare în coordonate normalizate (NDC)
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    // 2. Transformare în gama [0,1]
    projCoords = projCoords * 0.5 + 0.5;
    
    // Dacă suntem în afara hărții de umbre, nu e umbră
    if(projCoords.z > 1.0) return 0.0;

    // 3. Citim adâncimea din hartă
    float closestDepth = texture(shadowMap, projCoords.xy).r; 
    // 4. Adâncimea curentă a fragmentului
    float currentDepth = projCoords.z;
    
    // 5. Bias pentru a evita "Shadow Acne" (linii negre pe suprafață)
    float bias = max(0.002 * (1.0 - dot(normal, lightDir)), 0.0002);
    
    // 6. PCF (Percentage-Closer Filtering) pentru margini mai fine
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
    vec3 N = normalize(fragNormal);
    vec3 L = normalize(light_position - fragPosition);
    
    if (dot(N, L) < 0.0) N = -N;

    // 1. CALCUL SPOTLIGHT
    float theta = dot(-L, normalize(light_direction));

    float spotFactor = smoothstep(spot_outer_cutoff, spot_cutoff, theta);

    vec3 material_color = object_color;
    if (has_texture == 1)
    {
        material_color = texture(diffuseTexture, text_coord).rgb;
    }

    // 2. CALCUL ILUMINARE
    vec3 ambient = 0.2 * material_color;
    vec3 diffuse = vec3(0.0);
    vec3 specular = vec3(0.0);

    if (spotFactor > 0.0)
    {
        float dist = length(light_position - fragPosition);
        float att = 0.0;
        if (light_radius > 0.01) {
            att = clamp(1.0 - dist / light_radius, 0.0, 1.0);
            att = att * att; 
        }

        float diff = max(dot(N, L), 0.0);
        diffuse = diff * light_color * object_color * att * spotFactor;

        vec3 V = normalize(light_position - fragPosition);
        vec3 R = reflect(-L, N);
        float spec = pow(max(dot(V, R), 0.0), 32.0);
        specular = vec3(0.3) * spec * att * spotFactor;
    }

    // 3. CALCUL UMBRĂ
    vec4 fragPosLightSpace = lightSpaceMatrix * vec4(fragPosition, 1.0);
    float shadow = ShadowCalculation(fragPosLightSpace, N, L);

    // 4. REZULTAT FINAL
    vec3 lighting = ambient + (1.0 - shadow) * (diffuse + specular);
    
    out_color = vec4(lighting, 1.0);
}