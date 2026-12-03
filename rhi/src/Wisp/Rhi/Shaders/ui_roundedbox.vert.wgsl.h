#pragma once
inline constexpr char ui_roundedbox_vert_wgsl[] = R"wgsl(
struct gl_PerVertex {
  gl_Position : vec4<f32>,
  gl_PointSize : f32,
  gl_ClipDistance : array<f32, 1u>,
  gl_CullDistance : array<f32, 1u>,
}

var<private> v : gl_PerVertex;

struct PC_1 {
  projection : mat4x4<f32>,
  radii : vec4<f32>,
  outlineWidth : f32,
  outlineColour : vec4<f32>,
  halfSize : vec2<f32>,
}

@group(1) @binding(0) var<storage, read> pc : PC_1;

var<private> vCol : vec4<f32>;

var<private> vUV : vec2<f32>;

var<private> vRadii : vec4<f32>;

var<private> vOutlineWidth : f32;

var<private> vOutlineColour : vec4<f32>;

var<private> vHalfSize : vec2<f32>;

fn main_inner(aPos : vec3<f32>, aCol : vec4<f32>, aUV : vec2<f32>) {
  v.gl_Position = (pc.projection * vec4<f32>(aPos.x, aPos.y, aPos.z, 1.0f));
  vCol = aCol;
  vUV = aUV;
  vRadii = pc.radii;
  vOutlineWidth = pc.outlineWidth;
  vOutlineColour = pc.outlineColour;
  vHalfSize = pc.halfSize;
  v.gl_Position.y = -(v.gl_Position.y);
}

struct tint_symbol {
  @builtin(position)
  gl_Position : vec4<f32>,
  @location(0u)
  vCol : vec4<f32>,
  @location(1u)
  vUV : vec2<f32>,
  @location(2u) @interpolate(flat)
  vRadii : vec4<f32>,
  @location(3u) @interpolate(flat)
  vOutlineWidth : f32,
  @location(4u) @interpolate(flat)
  vOutlineColour : vec4<f32>,
  @location(5u) @interpolate(flat)
  vHalfSize : vec2<f32>,
}

@vertex
fn main(@location(0u) aPos : vec3<f32>, @location(2u) aCol : vec4<f32>, @location(1u) aUV : vec2<f32>) -> tint_symbol {
  main_inner(aPos, aCol, aUV);
  return tint_symbol(v.gl_Position, vCol, vUV, vRadii, vOutlineWidth, vOutlineColour, vHalfSize);
}
)wgsl";
