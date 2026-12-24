#version 440

// Color Splitter: Shows or replaces single channels of a color space

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Uniforms {
    vec4 values;            // Replacements for the channels
    ivec4 enable;           // Selects the channels to be replaced
    int colorSpace;         // 0 = RGB, 1 = HSV, 2 = YUV, 3 = YIQ
    int channel;            // Channel to be shown, or 3 to show the picture
} u;

layout(binding = 1) uniform sampler2D src;

vec3 RGB2YUV(vec3 rgb)
{
    return vec3(dot(rgb, vec3(0.299, 0.587, 0.114)),
                dot(rgb, vec3(-0.14713, -0.28886, 0.436)),
                dot(rgb, vec3(0.615, -0.51499, -0.10001)));
}

vec3 YUV2RGB(vec3 yuv)
{
    return clamp(vec3(yuv.x + 1.13983 * yuv.z,
                      yuv.x - 0.39465 * yuv.y - 0.58060 * yuv.z,
                      yuv.x + 2.03211 * yuv.y), 0.0, 1.0);
}

vec3 RGB2YIQ(vec3 rgb)
{
    return vec3(dot(rgb, vec3(0.299, 0.587, 0.114)),
                dot(rgb, vec3(0.596, -0.274, -0.322)),
                dot(rgb, vec3(0.211, -0.523, 0.312)));
}

vec3 YIQ2RGB(vec3 yiq)
{
    return clamp(vec3(yiq.x + 0.956 * yiq.y + 0.621 * yiq.z,
                      yiq.x - 0.272 * yiq.y - 0.647 * yiq.z,
                      yiq.x - 1.106 * yiq.y + 1.703 * yiq.z), 0.0, 1.0);
}

vec3 RGB2HSV(vec3 rgb)
{
    float v = max(rgb.r, max(rgb.g, rgb.b));
    float d = v - min(rgb.r, min(rgb.g, rgb.b));

    if (d <= 0.0) return vec3(0.0, 0.0, v);

    float h = v == rgb.r ? (rgb.g - rgb.b) / d
            : v == rgb.g ? (rgb.b - rgb.r) / d + 2.0
                         : (rgb.r - rgb.g) / d + 4.0;

    return vec3(fract(h / 6.0), d / v, v);
}

vec3 HSV2RGB(vec3 hsv)
{
    vec3 p = abs(fract(hsv.xxx + vec3(1.0, 2.0 / 3.0, 1.0 / 3.0)) * 6.0 - 3.0);
    return hsv.z * mix(vec3(1.0), clamp(p - 1.0, 0.0, 1.0), hsv.y);
}

void main()
{
    vec3 color = textureLod(src, uv, 0.0).rgb;

    switch (u.colorSpace) {

        case 1: color = RGB2HSV(color); break;
        case 2: color = RGB2YUV(color); break;
        case 3: color = RGB2YIQ(color); break;
        default: break;
    }

    if (u.channel < 3) {

        color = vec3(color[u.channel]);

    } else {

        for (int i = 0; i < 3; i++) if (u.enable[i] != 0) color[i] = u.values[i];

        switch (u.colorSpace) {

            case 1: color = HSV2RGB(color); break;
            case 2: color = YUV2RGB(color); break;
            case 3: color = YIQ2RGB(color); break;
            default: break;
        }
    }

    fragColor = vec4(color, 1.0);
}
