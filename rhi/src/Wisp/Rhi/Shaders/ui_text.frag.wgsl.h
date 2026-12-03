#pragma once
inline constexpr char ui_text_frag_wgsl[] = R"wgsl(
@group(0u) @binding(0u) var u_Texture : texture_2d<f32>;

@group(0u) @binding(1u) var u_Sampler : sampler;

var<private> outCol : vec4<f32>;

fn main_inner(vUV : vec2<f32>, vCol : vec4<f32>) {
  var a : f32;
  a = textureSample(u_Texture, u_Sampler, vUV).w;
  outCol = (vCol * vec4<f32>(1.0f, 1.0f, 1.0f, a));
}

@fragment
fn main(@location(1u) vUV : vec2<f32>, @location(0u) vCol : vec4<f32>) -> @location(0u) vec4<f32> {
  main_inner(vUV, vCol);
  return outCol;
}
)wgsl";
