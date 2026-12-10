#pragma once
inline constexpr char ui_roundedbox_frag_wgsl[] = R"wgsl(
var<private> outCol : vec4<f32>;

struct PC {
  tint_pad_0 : u32,
  tint_pad_4 : u32,
  tint_pad_8 : u32,
  tint_pad_12 : u32,
  tint_pad_16 : u32,
  tint_pad_20 : u32,
  tint_pad_24 : u32,
  tint_pad_28 : u32,
  tint_pad_32 : u32,
  tint_pad_36 : u32,
  tint_pad_40 : u32,
  tint_pad_44 : u32,
  tint_pad_48 : u32,
  tint_pad_52 : u32,
  tint_pad_56 : u32,
  tint_pad_60 : u32,
  tint_pad_64 : u32,
  tint_pad_68 : u32,
  tint_pad_72 : u32,
  tint_pad_76 : u32,
  tint_pad_80 : u32,
  tint_pad_84 : u32,
  tint_pad_88 : u32,
  tint_pad_92 : u32,
  tint_pad_96 : u32,
  tint_pad_100 : u32,
  tint_pad_104 : u32,
  tint_pad_108 : u32,
  tint_pad_112 : u32,
  tint_pad_116 : u32,
  encode : vec2<f32>,
}

@group(1) @binding(0) var<storage, read> pc : PC;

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
  var param_3 : vec4<f32>;
  var param_4 : vec4<f32>;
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
  let v_6 = pc.encode;
  param_3 = outCol;
  param_4 = vec4<f32>(v_6.x, v_6.y, 0.0f, 0.0f);
  outCol = v_7(&(param_3), &(param_4));
}

fn v_7(c : ptr<function, vec4<f32>>, encode : ptr<function, vec4<f32>>) -> vec4<f32> {
  var s : vec3<f32>;
  var linear : vec3<f32>;
  if (((*(encode)).x > 0.5f)) {
    s = max((*(c)).xyz, vec3<f32>());
    linear = select(pow(((s + vec3<f32>(0.05499999970197677612f)) / vec3<f32>(1.05499994754791259766f)), vec3<f32>(2.40000009536743164062f)), (s / vec3<f32>(12.9200000762939453125f)), (s <= vec3<f32>(0.04044999927282333374f)));
    let v_8 = (linear * (*(encode)).y);
    (*(c)).x = v_8.x;
    (*(c)).y = v_8.y;
    (*(c)).z = v_8.z;
  }
  return *(c);
}

fn v_2(p : ptr<function, vec2<f32>>, b : ptr<function, vec2<f32>>, r : ptr<function, vec4<f32>>) -> f32 {
  var v_9 : vec2<f32>;
  var v_10 : f32;
  var q : vec2<f32>;
  if (((*(p)).x > 0.0f)) {
    v_9 = (*(r)).yw;
  } else {
    v_9 = (*(r)).xz;
  }
  let v_11 = v_9;
  (*(r)).x = v_11.x;
  (*(r)).y = v_11.y;
  if (((*(p)).y > 0.0f)) {
    v_10 = (*(r)).x;
  } else {
    v_10 = (*(r)).y;
  }
  (*(r)).x = v_10;
  let v_12 = (abs(*(p)) - *(b));
  let v_13 = (*(r)).x;
  q = (v_12 + vec2<f32>(v_13, v_13));
  return ((min(max(q.x, q.y), 0.0f) + length(max(q, vec2<f32>()))) - (*(r)).x);
}

@fragment
fn main(@location(1u) vUV : vec2<f32>, @location(5u) @interpolate(flat) vHalfSize : vec2<f32>, @location(2u) @interpolate(flat) vRadii : vec4<f32>, @location(0u) vCol : vec4<f32>, @location(3u) @interpolate(flat) vOutlineWidth : f32, @location(4u) @interpolate(flat) vOutlineColour : vec4<f32>) -> @location(0u) vec4<f32> {
  main_inner(vUV, vHalfSize, vRadii, vCol, vOutlineWidth, vOutlineColour);
  return outCol;
}
)wgsl";
