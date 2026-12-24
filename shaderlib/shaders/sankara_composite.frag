#version 440

// Sankara, step 2: Combines the luma channel with the filtered chroma channels

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Uniforms {
    float brightness;
    float contrast;
    float saturation;
    float tint;
} u;

layout(binding = 1) uniform sampler2D luma;         // Luma in the first channel
layout(binding = 2) uniform sampler2D chroma;       // Chroma in the other two channels

void main()
{
    float y = textureLod(luma, uv, 0.0).x;
    vec2 c = textureLod(chroma, uv, 0.0).yz - 0.5;

    y = (y - 0.5) * u.contrast + 0.5 + u.brightness;

    float cosA = cos(u.tint), sinA = sin(u.tint);
    c = vec2(c.x * cosA - c.y * sinA, c.x * sinA + c.y * cosA) * u.saturation;

    fragColor = vec4(y, c + 0.5, 1.0);
}
