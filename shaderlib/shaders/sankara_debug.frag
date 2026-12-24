#version 440

// Sankara: Shows one of the intermediate textures

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Uniforms {
    int mode;               // 0 = as is, 1 = YCC, 2 ... 4 = a single channel
    int pal;
    float level;            // Mipmap level
} u;

layout(binding = 1) uniform sampler2D src;

// YUV (PAL) or YIQ (NTSC). The two chroma channels are stored with an offset of 0.5.
vec3 YCC2RGB(vec3 ycc, bool pal)
{
    float y = ycc.x, c1 = ycc.y - 0.5, c2 = ycc.z - 0.5;

    vec3 rgb = pal ? vec3(y + 1.13983 * c2,
                          y - 0.39465 * c1 - 0.58060 * c2,
                          y + 2.03211 * c1)
                   : vec3(y + 0.956 * c1 + 0.621 * c2,
                          y - 0.272 * c1 - 0.647 * c2,
                          y - 1.106 * c1 + 1.703 * c2);

    return clamp(rgb, 0.0, 1.0);
}

void main()
{
    vec3 color = textureLod(src, uv, u.level).rgb;

    if (u.mode == 1) color = YCC2RGB(color, u.pal != 0);
    if (u.mode >= 2) color = vec3(color[u.mode - 2]);

    fragColor = vec4(color, 1.0);
}
