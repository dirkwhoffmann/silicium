#version 440

// Color Filter: Shows the picture in the colors of a monochrome monitor

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Uniforms {
    int palette;            // See ColorFilter::settings()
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

void main()
{
    vec3 yuv = RGB2YUV(pow(textureLod(src, uv, 0.0).rgb, vec3(2.2)));

    switch (u.palette) {

        case 1: yuv.yz = vec2(0.0, 0.0); break;                     // Black and white
        case 2: yuv.yz = vec2(-8.0, 5.0) / 255.0; break;            // Paper white
        case 3: yuv.yz = vec2(-99.0, -64.0) / 255.0; break;         // Green
        case 4: yuv.yz = vec2(-104.0, 50.0) / 255.0; break;         // Amber
        case 5: yuv.yz = vec2(-31.0, 26.0) / 255.0; break;          // Sepia
        default: break;
    }

    fragColor = vec4(pow(YUV2RGB(yuv), vec3(1.0 / 2.2)), 1.0);
}
