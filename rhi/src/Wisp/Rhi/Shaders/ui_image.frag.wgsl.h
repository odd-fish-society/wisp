#pragma once
inline constexpr char ui_image_frag_wgsl[] = R"wgsl(
var<private> outCol : vec4<f32>;

@group(0u) @binding(0u) var u_Texture : texture_2d<f32>;

@group(0u) @binding(1u) var u_Sampler : sampler;

fn main_inner(vUV : vec2<f32>, vCol : vec4<f32>) {
  outCol = (textureSample(u_Texture, u_Sampler, vUV) * vCol);
}

@fragment
fn main(@location(1u) vUV : vec2<f32>, @location(0u) vCol : vec4<f32>) -> @location(0u) vec4<f32> {
  main_inner(vUV, vCol);
  return outCol;
}
)wgsl";
