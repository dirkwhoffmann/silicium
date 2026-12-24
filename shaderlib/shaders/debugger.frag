#version 440

// Compares the effect with the original (see Debugger)

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Uniforms {
    int area;               // 1 = upper left, 2 = upper right, 3 = lower left, 4 = lower right
    int mode;               // 0 = effect, 1 = difference, 2 - 4 = red, green, blue, 5 = luminance
    vec2 split;             // Size of the area
} u;

layout(binding = 1) uniform sampler2D original;
layout(binding = 2) uniform sampler2D effect;

void main()
{
    vec3 org = textureLod(original, uv, 0.0).rgb;
    vec3 fx = textureLod(effect, uv, 0.0).rgb;

    // Distance to the corner the area belongs to
    vec2 dist = vec2(u.area == 2 || u.area == 4 ? 1.0 - uv.x : uv.x,
                     u.area == 3 || u.area == 4 ? 1.0 - uv.y : uv.y);

    vec3 color = org;

    if (all(lessThan(dist, u.split))) {

        vec3 diff = abs(fx - org);

        switch (u.mode) {

            case 0:  color = fx; break;
            case 1:  color = diff; break;
            case 2:  color = diff.rrr; break;
            case 3:  color = diff.ggg; break;
            case 4:  color = diff.bbb; break;
            default: color = vec3(dot(diff, vec3(0.299, 0.587, 0.114))); break;
        }
    }
    fragColor = vec4(color, 1.0);
}
