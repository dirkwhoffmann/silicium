#version 440

// Cuts out a part of a texture and scales it (see Resampler)

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Uniforms {
    vec4 rect;              // Cut-out (x, y, width, height)
} u;

layout(binding = 1) uniform sampler2D src;

void main()
{
    fragColor = vec4(textureLod(src, u.rect.xy + uv * u.rect.zw, 0.0).rgb, 1.0);
}
