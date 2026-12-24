#version 440

// Sankara, step 3: Applies the scanlines, the bloom effect, and the dot mask

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Uniforms {
    vec4 weights[2];        // Weights of all scanlines
    int pal;
    float gammaOutput;
    float brightBoost;
    float outHeight;        // Height of the output texture
    int scanlines;          // Enables the scanline effect
    int scanlineDistance;
    float scanlineBlur;
    float scanlineBloom;
    float scanlineGain;
    float scanlineLoss;
    int bloom;              // Enables the bloom effect
    int dotmask;            // Enables the dot mask
    float dotmaskBlur;
    float dotmaskGain;
    float dotmaskLoss;
} u;

layout(binding = 1) uniform sampler2D ycc;
layout(binding = 2) uniform sampler2D bloomTex;
layout(binding = 3) uniform sampler2D dotmaskTex;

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

// Remaps the unit interval. Values of 'a' below 0.5 brighten the picture, values
// above 0.5 darken it. 'gain' and 'loss' control the strength of both effects.
float remap(float x, float a, float gain, float loss)
{
    a *= 2.0;
    a = a < 1.0 ? mix(0.5 - 0.5 * abs(gain), 0.5, a) : mix(0.5, 0.5 + 0.5 * abs(loss), a - 1.0);
    return pow(max(x, 0.0), 0.25 + 4.0 * a * a);
}

void main()
{
    vec3 color = textureLod(ycc, uv, 0.0).rgb;

    if (u.scanlines != 0) {

        // Compute the distance to the center of the scanline
        int line = int(floor(uv.y * u.outHeight)) % (2 * u.scanlineDistance);
        if (line >= u.scanlineDistance) line = 2 * u.scanlineDistance - 1 - line;

        // Blur the picture
        color = mix(color, textureLod(ycc, uv, u.scanlineBlur).rgb, u.scanlineBloom);

        // Modulate the brightness
        color.x = remap(color.x, 1.0 - u.weights[line / 4][line % 4], u.scanlineGain, u.scanlineLoss);
    }

    if (u.bloom != 0) color.x = min(color.x + textureLod(bloomTex, uv, 0.0).x, 1.0);

    color = YCC2RGB(color, u.pal != 0);

    if (u.dotmask != 0) {

        vec3 mask = textureLod(dotmaskTex, uv, u.dotmaskBlur).rgb;
        vec3 range = min(color, 1.0 - color);
        color += range * (u.dotmaskGain * mask + u.dotmaskLoss * (1.0 - mask));
    }

    color = pow(max(color * u.brightBoost, 0.0), vec3(1.0 / u.gammaOutput));
    fragColor = vec4(color, 1.0);
}
