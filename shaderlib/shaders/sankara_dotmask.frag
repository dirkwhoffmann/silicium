#version 440

// Sankara: Fills the dot mask texture by repeating a small pattern

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Uniforms {
    ivec2 outSize;          // Size of the dot mask texture
    int cellSize;           // Size of a cell of the pattern in pixels
} u;

layout(binding = 1) uniform sampler2D pattern;

void main()
{
    ivec2 grid = u.cellSize * textureSize(pattern, 0);
    ivec2 pos = ivec2(floor(uv * vec2(u.outSize)));

    // The linear filter softens the transitions between the cells
    fragColor = vec4(textureLod(pattern, (vec2(pos % grid) + 0.5) / vec2(grid), 0.0).rgb, 1.0);
}
