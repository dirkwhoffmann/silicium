#version 440

// One direction of a separable blur filter. Pixels outside the picture have the
// color of the closest border pixel.

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Uniforms {
    ivec2 direction;        // (1,0) = horizontal, (0,1) = vertical
    int type;               // See Blur::Type
    int radius;             // Number of pixels on each side
    float sigma;            // Standard deviation (Gauss filter only)
} u;

layout(binding = 1) uniform sampler2D src;

const int BOX = 0;
const int TENT = 1;
const int GAUSS = 2;

float weight(int distance)
{
    if (u.type == TENT) return float(u.radius + 1 - distance);
    if (u.type == GAUSS) return exp(-0.5 * float(distance * distance) / (u.sigma * u.sigma));
    return 1.0;
}

void main()
{
    ivec2 size = textureSize(src, 0);
    ivec2 pos = ivec2(floor(uv * vec2(size)));

    vec4 sum = vec4(0.0);
    float total = 0.0;

    for (int i = -u.radius; i <= u.radius; i++) {

        float w = weight(abs(i));
        sum += w * texelFetch(src, clamp(pos + i * u.direction, ivec2(0), size - 1), 0);
        total += w;
    }
    fragColor = sum / total;
}
