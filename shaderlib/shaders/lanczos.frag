#version 440

// Scales a texture in one direction with a Lanczos filter (see Resampler)

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Uniforms {
    float origin;           // Start of the cut-out in texels
    float scale;            // Number of texels per output pixel
    float outSize;          // Number of output pixels
    int vertical;           // Direction
} u;

layout(binding = 1) uniform sampler2D src;

const float PI = 3.14159265358979;
const float LOBES = 3.0;

float lanczos(float x)
{
    x = abs(x);
    if (x < 1e-4) return 1.0;
    if (x >= LOBES) return 0.0;
    x *= PI;
    return LOBES * sin(x) * sin(x / LOBES) / (x * x);
}

void main()
{
    ivec2 last = textureSize(src, 0) - 1;
    float pixel = floor((u.vertical != 0 ? uv.y : uv.x) * u.outSize) + 0.5;

    // Position in the source, relative to the centers of the texels
    float center = u.origin + pixel * u.scale - 0.5;

    // The filter gets wider if the picture shrinks. The limit bounds the loop.
    float width = clamp(u.scale, 1.0, 20.0);
    int first = int(ceil(center - LOBES * width));
    int count = int(floor(center + LOBES * width)) - first + 1;

    // The other direction isn't scaled
    int other = int(floor((u.vertical != 0 ? uv.x * float(last.x + 1) : uv.y * float(last.y + 1))));

    vec3 sum = vec3(0.0);
    float total = 0.0;

    for (int i = 0; i < count; i++) {

        float weight = lanczos((float(first + i) - center) / width);
        ivec2 pos = u.vertical != 0 ? ivec2(other, first + i) : ivec2(first + i, other);
        sum += weight * texelFetch(src, clamp(pos, ivec2(0), last), 0).rgb;
        total += weight;
    }
    fragColor = vec4(sum / total, 1.0);
}
