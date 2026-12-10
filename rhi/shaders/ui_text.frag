#version 450
// The texture: on Vulkan the global set's combined array (binding 0) at the
// index the resource table pushes past the matrix; WISP_TARGET_WEBGPU's one
// texture slot is the texture at binding 0 and its sampler at 1.
// The output encode follows the index, at 80.
#if !defined(WISP_TARGET_WEBGPU)
#extension GL_EXT_nonuniform_qualifier : require
layout(push_constant) uniform PC { mat4 projection; uint texIndex; layout(offset = 80) vec4 encode; } pc;
#else
layout(push_constant) uniform PC { layout(offset = 80) vec4 encode; } pc;
#endif
layout(location = 0) in vec4 vCol;
layout(location = 1) in vec2 vUV;
layout(location = 0) out vec4 outCol;
#if defined(WISP_TARGET_WEBGPU)
layout(set = 0, binding = 0) uniform texture2D u_Texture;
layout(set = 0, binding = 1) uniform sampler u_Sampler;
#define WISP_TEXTURE sampler2D(u_Texture, u_Sampler)
#else
layout(binding = 0) uniform sampler2D u_Textures[];
#define WISP_TEXTURE u_Textures[nonuniformEXT(int(pc.texIndex))]
#endif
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
void main() { float a = texture(WISP_TEXTURE, vUV).a; outCol = WispEncode(vCol * vec4(1.0, 1.0, 1.0, a), pc.encode); }
