#version 450
// The texture: on Vulkan the global set's combined array (binding 0) at the
// index the resource table pushes past the matrix; WISP_TARGET_WEBGPU's one
// texture slot is the texture at binding 0 and its sampler at 1.
#if !defined(WISP_TARGET_WEBGPU)
#extension GL_EXT_nonuniform_qualifier : require
layout(push_constant) uniform PC { mat4 projection; uint texIndex; } pc;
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
void main() { float a = texture(WISP_TEXTURE, vUV).a; outCol = vCol * vec4(1.0, 1.0, 1.0, a); }
