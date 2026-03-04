#version 330

// Input
in vec2 texture_coord;

// Uniforms
uniform sampler2D textureImage;
uniform sampler2D textureExtra;
uniform ivec2 screenSize;
uniform int outputMode; 

uniform vec2 u_focusNode;
uniform float u_focusRadius;
uniform int flipVertical;
uniform vec2 u_blurDir; 

// Output MRT
layout(location = 0) out vec4 out_color0;
layout(location = 1) out vec4 out_color1;

const float MAX_BLUR_RADIUS = 20.0;
const float PI = 3.14159265359;

vec2 textureCoord = vec2(texture_coord.x, (flipVertical != 0) ? 1.0 - texture_coord.y : texture_coord.y);

float gaussian(float x, float sigma) {
    return (1.0 / (sqrt(2.0 * PI) * sigma)) * exp(-(x * x) / (2.0 * sigma * sigma));
}

void pass_ComputeAndBlur() {
    float dist = distance(gl_FragCoord.xy, u_focusNode);
    float normalizedDist = (dist - u_focusRadius) / (u_focusRadius * 2.0);
    float blurAmt = clamp(normalizedDist, 0.0, 1.0);

    vec2 texelSize = 1.0 / vec2(screenSize);
    
    if (blurAmt < 0.01) {
        out_color0 = texture(textureImage, textureCoord);
        out_color1 = vec4(texture(textureImage, textureCoord).rgb, blurAmt);
        return;
    }

    float radius = MAX_BLUR_RADIUS * blurAmt;
    float sigma = radius / 2.0;
    if (sigma < 1.0) sigma = 1.0;

    vec4 sum = vec4(0);
    float wSum = 0;
    int r = int(radius);

    for(int i = -r; i <= r; i++) {
        float w = gaussian(float(i), sigma);
        vec2 offset = u_blurDir * float(i) * texelSize;
        sum += texture(textureImage, textureCoord + offset) * w;
        wSum += w;
    }

    out_color0 = sum / wSum;
    out_color1 = vec4(texture(textureImage, textureCoord).rgb, blurAmt);
}

vec4 pass_ReadAndBlur() {
    float blurAmt = texture(textureExtra, textureCoord).a;
    
    if (blurAmt < 0.01) return texture(textureImage, textureCoord);

    vec2 texelSize = 1.0 / vec2(screenSize);
    float radius = MAX_BLUR_RADIUS * blurAmt;
    float sigma = radius / 2.0;
    if (sigma < 1.0) sigma = 1.0;

    vec4 sum = vec4(0);
    float wSum = 0;
    int r = int(radius);

    for(int i = -r; i <= r; i++) {
        float w = gaussian(float(i), sigma);
        vec2 offset = u_blurDir * float(i) * texelSize;
        sum += texture(textureImage, textureCoord + offset) * w;
        wSum += w;
    }
    return sum / wSum;
}

vec4 getCircles() {
    float dist = distance(gl_FragCoord.xy, u_focusNode);
    vec4 col = vec4(0);
    if (abs(dist - u_focusRadius) < 2.0) col = vec4(1, 0, 0, 0.8);
    else if (abs(dist - u_focusRadius/2.0) < 1.0) col = vec4(1, 1, 1, 0.4);
    else if (abs(dist - u_focusRadius/4.0) < 1.0) col = vec4(1, 1, 1, 0.4);
    return col;
}

void main() {
    out_color0 = vec4(0);
    out_color1 = vec4(0);

    switch(outputMode) {
        case 1: // Pass 1
            pass_ComputeAndBlur();
            break;
            
        case 2: // Pass 2 
            out_color0 = pass_ReadAndBlur();
            break;
            
        case 3: // Circles Overlay
            out_color0 = getCircles();
            break;
            
        default:
            out_color0 = texture(textureImage, textureCoord);
            break;
    }
}