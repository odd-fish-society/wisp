#pragma once
inline constexpr char ui_text_frag_wgsl[] = R"wgsl(
@group(0u) @binding(0u) var u_Texture : texture_2d<f32>;

@group(0u) @binding(1u) var u_Sampler : sampler;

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
  encode : vec4<f32>,
}

@group(1) @binding(0) var<storage, read> pc : PC;

fn main_inner(vUV : vec2<f32>, vCol : vec4<f32>) {
  var a : f32;
  var param : vec4<f32>;
  var param_1 : vec4<f32>;
  a = textureSample(u_Texture, u_Sampler, vUV).w;
  param = (vCol * vec4<f32>(1.0f, 1.0f, 1.0f, a));
  param_1 = pc.encode;
  outCol = v(&(param), &(param_1));
}

fn v(c : ptr<function, vec4<f32>>, encode : ptr<function, vec4<f32>>) -> vec4<f32> {
  var s : vec3<f32>;
  var linear : vec3<f32>;
  if (((*(encode)).x > 0.5f)) {
    s = max((*(c)).xyz, vec3<f32>());
    linear = select(pow(((s + vec3<f32>(0.05499999970197677612f)) / vec3<f32>(1.05499994754791259766f)), vec3<f32>(2.40000009536743164062f)), (s / vec3<f32>(12.9200000762939453125f)), (s <= vec3<f32>(0.04044999927282333374f)));
    let v_1 = (linear * (*(encode)).y);
    (*(c)).x = v_1.x;
    (*(c)).y = v_1.y;
    (*(c)).z = v_1.z;
  }
  return *(c);
}

@fragment
fn main(@location(1u) vUV : vec2<f32>, @location(0u) vCol : vec4<f32>) -> @location(0u) vec4<f32> {
  main_inner(vUV, vCol);
  return outCol;
}
)wgsl";
