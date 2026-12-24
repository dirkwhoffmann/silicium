#version 440

// CRT Easy: Emulates a cathode ray tube with a single pass
//
// Based on RetroVisor's port of crt-easymode by EasyMode (GPL)
// https://github.com/libretro/common-shaders/blob/master/crt/shaders/crt-easymode.cg

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Uniforms {
    vec2 outSize;           // Size of the output in points
    float brightBoost;
    float dilation;
    float gammaInput;
    float gammaOutput;
    float maskSize;
    float maskStagger;
    float maskStrength;
    float maskDotWidth;
    float maskDotHeight;
    float beamWidthMin;
    float beamWidthMax;
    float brightMin;
    float brightMax;
    float cutoff;
    float scanlineStrength;
    float sharpnessH;
    float sharpnessV;
    int lanczos;
} u;

layout(binding = 1) uniform sampler2D src;

const float PI = 3.14159265358979;

float curveDistance(float x, float sharp)
{
    float d = x - step(0.5, x);
    float curve = 0.5 - sqrt(0.25 - d * d) * (x <= 0.5 ? 1.0 : -1.0);
    return mix(x, curve, sharp);
}

vec3 texel(ivec2 pos)
{
    return texelFetch(src, clamp(pos, ivec2(0), textureSize(src, 0) - 1), 0).rgb;
}

vec3 dilated(ivec2 pos)
{
    vec3 color = texel(pos);
    return color * mix(vec3(1.0), color, u.dilation);
}

// Interpolates between four pixels in a row
vec3 lanczosRow(ivec2 pos, vec4 coeffs)
{
    vec3 a = dilated(pos - ivec2(1, 0)), b = dilated(pos);
    vec3 c = dilated(pos + ivec2(1, 0)), d = dilated(pos + ivec2(2, 0));

    return clamp(coeffs.x * a + coeffs.y * b + coeffs.z * c + coeffs.w * d, min(b, c), max(b, c));
}

void main()
{
    vec2 position = uv * vec2(textureSize(src, 0)) - 0.5;
    ivec2 pos = ivec2(floor(position));
    vec2 dist = fract(position);

    // Scale the picture
    vec3 upper, lower;

    if (u.lanczos != 0) {

        float x = curveDistance(dist.x, u.sharpnessH * u.sharpnessH);

        vec4 coeffs = max(abs(PI * vec4(1.0 + x, x, 1.0 - x, 2.0 - x)), 1e-5);
        coeffs = 2.0 * sin(coeffs) * sin(coeffs / 2.0) / (coeffs * coeffs);
        coeffs /= dot(coeffs, vec4(1.0));

        upper = lanczosRow(pos, coeffs);
        lower = lanczosRow(pos + ivec2(0, 1), coeffs);

    } else {

        float x = curveDistance(dist.x, u.sharpnessH);

        upper = mix(texel(pos), texel(pos + ivec2(1, 0)), x);
        lower = mix(texel(pos + ivec2(0, 1)), texel(pos + ivec2(1, 1)), x);
    }

    vec3 color = mix(upper, lower, curveDistance(dist.y, u.sharpnessV));
    color = pow(color, vec3(u.gammaInput / (u.dilation + 1.0)));

    // Apply the scanlines. Bright parts are less affected. The highest cutoff
    // value (1000) means that the scanlines are never hidden.
    if (u.outSize.y < u.cutoff || u.cutoff >= 1000.0) {

        float luma = dot(color, vec3(0.2126, 0.7152, 0.0722));
        float bright = (max(color.r, max(color.g, color.b)) + luma) / 2.0;
        float beam = min(max(bright * u.beamWidthMax, u.beamWidthMin), u.beamWidthMax);
        float wave = clamp(cos(uv.y * 0.5 * PI * u.outSize.y) * 0.5 + 0.5, 0.0, 1.0);
        float weight = 1.0 - pow(wave, beam) * u.scanlineStrength;

        color *= mix(weight, 1.0, min(max(bright, u.brightMin), u.brightMax));
    }

    // Apply the dot mask
    vec2 cell = floor(uv * u.outSize / vec2(u.maskSize, u.maskDotHeight * u.maskSize));
    int dot = int(mod((cell.x + mod(cell.y, 2.0) * u.maskStagger) / u.maskDotWidth, 3.0));

    vec3 mask = vec3(1.0 - u.maskStrength);
    if (dot == 0) mask.r = 1.0; else if (dot == 1) mask.g = 1.0; else mask.b = 1.0;

    color = pow(color * mask, vec3(1.0 / u.gammaOutput));
    fragColor = vec4(color * u.brightBoost, 1.0);
}
