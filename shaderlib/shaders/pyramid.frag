#version 440

// Computes a mipmap level from the previous one: a Gauss filter with 5 x 5 pixels
// that is centered at every second pixel. This is what MPSImageGaussianPyramid
// does, which RetroVisor uses. The result is smoother than with standard mipmaps.

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Uniforms {
    ivec2 outSize;          // Size of the new level
} u;

layout(binding = 1) uniform sampler2D src;

const float weights[5] = float[](0.0625, 0.25, 0.375, 0.25, 0.0625);

void main()
{
    ivec2 last = textureSize(src, 0) - 1;
    ivec2 center = 2 * ivec2(floor(uv * vec2(u.outSize)));

    vec4 sum = vec4(0.0);
    for (int y = 0; y < 5; y++) {
        for (int x = 0; x < 5; x++) {

            ivec2 pos = clamp(center + ivec2(x - 2, y - 2), ivec2(0), last);
            sum += weights[x] * weights[y] * texelFetch(src, pos, 0);
        }
    }
    fragColor = sum;
}
