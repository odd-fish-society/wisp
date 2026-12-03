#pragma once
inline constexpr char ui_roundedbox_frag_wgsl[] = R"wgsl(
var<private> outCol : vec4<f32>;

fn main_inner(vUV : vec2<f32>, vHalfSize : vec2<f32>, vRadii : vec4<f32>, vCol : vec4<f32>, vOutlineWidth : f32, vOutlineColour : vec4<f32>) {
  var p : vec2<f32>;
  var r : vec4<f32>;
  var m : f32;
  var d : f32;
  var param : vec2<f32>;
  var param_1 : vec2<f32>;
  var param_2 : vec4<f32>;
  var aa : f32;
  var fillAlpha : f32;
  var outer : f32;
  var outerAA : f32;
  var ring : f32;
  p = (((vUV - vec2<f32>(0.5f)) * 2.0f) * vHalfSize);
  r = vRadii;
  m = min(vHalfSize.x, vHalfSize.y);
  let v = r;
  let v_1 = m;
  r = min(v, vec4<f32>(v_1, v_1, v_1, v_1));
  param = p;
  param_1 = vHalfSize;
  param_2 = r;
  d = v_2(&(param), &(param_1), &(param_2));
  aa = fwidth(d);
  fillAlpha = (1.0f - smoothstep(-(aa), aa, d));
  outCol = vCol;
  let v_3 = fillAlpha;
  outCol.w = (outCol.w * v_3);
  outer = (abs(d) - vOutlineWidth);
  outerAA = fwidth(outer);
  if ((vOutlineWidth > 0.0f)) {
    ring = (1.0f - smoothstep(-(outerAA), outerAA, outer));
    let v_4 = outCol;
    let v_5 = ring;
    outCol = mix(v_4, vOutlineColour, vec4<f32>(v_5, v_5, v_5, v_5));
  }
}

fn v_2(p : ptr<function, vec2<f32>>, b : ptr<function, vec2<f32>>, r : ptr<function, vec4<f32>>) -> f32 {
  var v_6 : vec2<f32>;
  var v_7 : f32;
  var q : vec2<f32>;
  if (((*(p)).x > 0.0f)) {
    v_6 = (*(r)).yw;
  } else {
    v_6 = (*(r)).xz;
  }
  let v_8 = v_6;
  (*(r)).x = v_8.x;
  (*(r)).y = v_8.y;
  if (((*(p)).y > 0.0f)) {
    v_7 = (*(r)).x;
  } else {
    v_7 = (*(r)).y;
  }
  (*(r)).x = v_7;
  let v_9 = (abs(*(p)) - *(b));
  let v_10 = (*(r)).x;
  q = (v_9 + vec2<f32>(v_10, v_10));
  return ((min(max(q.x, q.y), 0.0f) + length(max(q, vec2<f32>()))) - (*(r)).x);
}

@fragment
fn main(@location(1u) vUV : vec2<f32>, @location(5u) @interpolate(flat) vHalfSize : vec2<f32>, @location(2u) @interpolate(flat) vRadii : vec4<f32>, @location(0u) vCol : vec4<f32>, @location(3u) @interpolate(flat) vOutlineWidth : f32, @location(4u) @interpolate(flat) vOutlineColour : vec4<f32>) -> @location(0u) vec4<f32> {
  main_inner(vUV, vHalfSize, vRadii, vCol, vOutlineWidth, vOutlineColour);
  return outCol;
}
)wgsl";
