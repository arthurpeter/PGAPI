#version 330

// Input
in vec2 texture_coord;

// Uniform properties
uniform sampler2D textureImage;
uniform ivec2 screenSize;
uniform int flipVertical;
uniform int outputMode = 2; // 0: original, 1: grayscale, 2: blur, 3: median

// Output
layout(location = 0) out vec4 out_color;

// Local variables
vec2 textureCoord = vec2(texture_coord.x, (flipVertical != 0) ? 1 - texture_coord.y : texture_coord.y); // Flip texture


vec4 grayscale()
{
    vec4 color = texture(textureImage, textureCoord);
    float gray = 0.21 * color.r + 0.71 * color.g + 0.07 * color.b; 
    return vec4(gray, gray, gray,  0);
}


vec4 blur(int blurRadius)
{
    vec2 texelSize = 1.0f / screenSize;
    vec4 sum = vec4(0);
    for(int i = -blurRadius; i <= blurRadius; i++)
    {
        for(int j = -blurRadius; j <= blurRadius; j++)
        {
            sum += texture(textureImage, textureCoord + vec2(i, j) * texelSize);
        }
    }
        
    float samples = pow((2 * blurRadius + 1), 2);
    return sum / samples;
}

vec4 median(int filterSize)
{
    int size = filterSize * filterSize;
    vec3 colors[100];
    int index = 0;
    vec2 texelSize = 1.0f / screenSize;
    for(int i = -filterSize / 2; i <= filterSize / 2; i++)
    {
        for(int j = -filterSize / 2; j <= filterSize / 2; j++)
        {
            vec4 color = texture(textureImage, textureCoord + vec2(i, j) * texelSize);
            colors[index++] = color.rgb;
        }
    }
    // Sort colors by luminance
    for(int i = 0; i < size - 1; i++)
    {
        for(int j = i + 1; j < size; j++)
        {
            float lumI = dot(colors[i], vec3(0.21, 0.71, 0.07));
            float lumJ = dot(colors[j], vec3(0.21, 0.71, 0.07));
            if(lumI > lumJ)
            {
                vec3 temp = colors[i];
                colors[i] = colors[j];
                colors[j] = temp;
            }
        }
    }
    return vec4(colors[size / 2], 1.0);
}

vec4 getBlurredColor(vec2 coord)
{
    int blurRadius = 1; 
    vec2 texelSize = 1.0f / screenSize;
    vec4 sum = vec4(0);
    float samples = pow((2.0 * blurRadius + 1.0), 2.0);

    for(int i = -blurRadius; i <= blurRadius; i++)
    {
        for(int j = -blurRadius; j <= blurRadius; j++)
        {
            sum += texture(textureImage, coord + vec2(i, j) * texelSize);
        }
    }
    return sum / samples;
}

vec4 sobel(float threshold)
{
    vec2 texelSize = 1.0f / screenSize;
    
    float Gx = 0.0;
    float Gy = 0.0;

    for(int i = -1; i <= 1; i++)
    {
        for(int j = -1; j <= 1; j++)
        {
            //vec4 texColor = texture(textureImage, textureCoord + vec2(i, j) * texelSize);
            vec4 texColor = getBlurredColor(textureCoord + vec2(i, j) * texelSize);
            //vec4 texColor = blur(3);
            
            float intensity = 0.21 * texColor.r + 0.71 * texColor.g + 0.07 * texColor.b;

            if (i == -1) Gx -= intensity * (j == 0 ? 2.0 : 1.0);
            if (i ==  1) Gx += intensity * (j == 0 ? 2.0 : 1.0);

            if (j == -1) Gy -= intensity * (i == 0 ? 2.0 : 1.0);
            if (j ==  1) Gy += intensity * (i == 0 ? 2.0 : 1.0);
        }
    }

    float mag = sqrt(Gx * Gx + Gy * Gy);
    
    if (mag > threshold)
    {
        return vec4(1.0, 1.0, 1.0, 1.0);
    }
    else
    {
        return vec4(0.0, 0.0, 0.0, 1.0);
    }
}


void main()
{
    switch (outputMode)
    {
        case 1:
        {
            out_color = grayscale();
            break;
        }

        case 2:
        {
            out_color = blur(3);
            break;
        }

        case 3:
        {
            out_color = median(7);
            break;
        }

        case 4:
        {
            out_color = sobel(0.5);
            break;
        }

        default:
            out_color = texture(textureImage, textureCoord);
            break;
    }
}
