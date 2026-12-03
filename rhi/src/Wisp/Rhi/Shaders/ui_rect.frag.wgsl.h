#pragma once
inline constexpr char ui_rect_frag_wgsl[] = R"wgsl(
var<private> outCol : vec4<f32>;

fn main_inner(vCol : vec4<f32>, vUV : vec2<f32>) {
  outCol = vCol;
}

@fragment
fn main(@location(0u) vCol : vec4<f32>, @location(1u) vUV : vec2<f32>) -> @location(0u) vec4<f32> {
  main_inner(vCol, vUV);
  return outCol;
}
)wgsl";
