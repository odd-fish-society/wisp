# A shader's WGSL (tint's translation of its WebGPU SPIR-V) as a header:
# tint writes push constants as `var<immediate>`, which Hearth's WebGPU
# device reads from `@group(1) @binding(0) var<storage, read>`.
#
#     cmake -DWGSL=<tint output> -DOUTPUT=<header> -DNAME=<variable> -P Wgsl.cmake
file(READ ${WGSL} text)
string(REGEX REPLACE "var<immediate>[ \t]+([A-Za-z_][A-Za-z0-9_]*)[ \t]*:" "@group(1) @binding(0) var<storage, read> \\1 :" text "${text}")
file(WRITE ${OUTPUT} "#pragma once\ninline constexpr char ${NAME}[] = R\"wgsl(\n${text})wgsl\";\n")
