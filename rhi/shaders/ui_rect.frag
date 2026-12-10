#version 450
layout(push_constant) uniform PC { layout(offset = 64) vec4 encode; } pc;
layout(location = 0) in vec4 vCol;
layout(location = 1) in vec2 vUV;
layout(location = 0) out vec4 outCol;
// The target's encoding (RhiRenderer::SetLinearWhite): on an extended linear
// target (x = 1) the sRGB colour is decoded and scaled so white reads y;
// otherwise the colour is written as it is.
vec4 WispEncode(vec4 c, vec4 encode) {
    if (encode.x > 0.5) {
        vec3 s = max(c.rgb, vec3(0.0));
        vec3 linear = mix(pow((s + 0.055) / 1.055, vec3(2.4)), s / 12.92, lessThanEqual(s, vec3(0.04045)));
        c.rgb = linear * encode.y;
    }
    return c;
}
void main() { outCol = WispEncode(vCol, pc.encode); }
