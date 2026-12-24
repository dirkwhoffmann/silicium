#version 440

// One direction of a dilation filter: Each pixel takes the largest value in its
// neighborhood (for each color channel).

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Uniforms {
    ivec2 direction;        // (1,0) = horizontal, (0,1) = vertical
    int radius;             // Number of pixels on each side
} u;

layout(binding = 1) uniform sampler2D src;

void main()
{
    ivec2 size = textureSize(src, 0);
    ivec2 pos = ivec2(floor(uv * vec2(size)));

    vec4 result = vec4(0.0);
    for (int i = -u.radius; i <= u.radius; i++) {
        result = max(result, texelFetch(src, clamp(pos + i * u.direction, ivec2(0), size - 1), 0));
    }
    fragColor = result;
}
