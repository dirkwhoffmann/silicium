#version 440

// Sankara, step 1: Converts the picture from RGB to YUV (PAL) or YIQ (NTSC) and
// extracts the bright parts

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 ycc;
layout(location = 1) out vec4 bright;

layout(std140, binding = 0) uniform Uniforms {
    int pal;
    float gammaInput;
    float bloomThreshold;
    float bloomIntensity;
} u;

layout(binding = 1) uniform sampler2D src;

void main()
{
    vec3 rgb = pow(textureLod(src, uv, 0.0).rgb, vec3(u.gammaInput));

    float y = dot(rgb, vec3(0.299, 0.587, 0.114));
    vec2 chroma = u.pal != 0 ? vec2(dot(rgb, vec3(-0.14713, -0.28886, 0.436)),
                                    dot(rgb, vec3(0.615, -0.51499, -0.10001)))
                             : vec2(dot(rgb, vec3(0.596, -0.274, -0.322)),
                                    dot(rgb, vec3(0.211, -0.523, 0.312)));

    // The chroma channels can be negative
    ycc = vec4(y, chroma + 0.5, 1.0);

    float mask = smoothstep(u.bloomThreshold, 1.0, y);
    bright = vec4(y * mask * 2.0 * u.bloomIntensity, 0.0, 0.0, 1.0);
}
