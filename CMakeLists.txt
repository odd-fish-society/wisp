# Wisp - a retained-mode UI library: widgets, layout, docking, text, code
# and document views, drawn as batches a renderer records. This file is the
# standalone build and what a host's CMake build adds with add_subdirectory.
cmake_minimum_required(VERSION 3.20)

# The version is set once, in the header.
file(STRINGS src/Wisp/Version.h WISP_VERSION_LINE REGEX "^#define WISP_VERSION_STRING ")
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" WISP_VERSION_FROM_HEADER "${WISP_VERSION_LINE}")
project(wisp VERSION ${WISP_VERSION_FROM_HEADER} LANGUAGES C CXX)

if(CMAKE_VERSION VERSION_LESS 3.21)
    string(COMPARE EQUAL "${CMAKE_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}" PROJECT_IS_TOP_LEVEL)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)

option(WISP_BUILD_TESTS "Build the suite" ${PROJECT_IS_TOP_LEVEL})
option(WISP_DEBUG_TOOLS "Build the widget reflector and the focus overlay" ON)
option(WISP_RHI "Build wisp::rhi, the renderer and frame client on Hearth's GPU layer" ON)
# The UI shaders' SPIR-V and WGSL are committed (rhi/src/Wisp/Rhi/Shaders/);
# this builds the pinned glslang (and takes the pinned Dawn release's tint)
# to check them against the GLSL (wisp_shaders_check) or rewrite them
# (wisp_shaders_update).
option(WISP_SHADER_TOOLS "Build glslang and fetch tint for the shader check" OFF)
# address | undefined: the sanitizer the library and the suite build with.
set(WISP_SANITIZE "" CACHE STRING "Build with a sanitizer (address or undefined)")
# Checkouts to use instead of fetching the pinned commits below.
set(WISP_HEARTH_DIR "" CACHE PATH "A Hearth checkout (empty: fetch the pinned commit)")
set(WISP_TMATH_DIR "" CACHE PATH "A tmath checkout (empty: fetch the pinned commit)")
set(WISP_LANTERN_DIR "" CACHE PATH "A Lantern checkout (empty: fetch the pinned commit)")
set(WISP_RAPIDJSON_DIR "" CACHE PATH "A RapidJSON checkout (empty: fetch the pinned commit)")
set(WISP_STB_DIR "" CACHE PATH "An stb checkout (empty: fetch the pinned commit)")
set(WISP_HAMR_DIR "" CACHE PATH "A hamr checkout, for the suite's test library (empty: fetch the pinned commit)")
set(WISP_GLSLANG_DIR "" CACHE PATH "A glslang checkout, for the shader tools (empty: fetch the pinned tag)")
set(WISP_TINT "" CACHE FILEPATH "A tint binary, for the shader tools' WGSL (empty: fetch the pinned Dawn release's)")

# The pinned dependencies: Hearth (the host seam, the platform and, for
# wisp::rhi, the GPU layer and its window presenter), tmath
# (and glm through it), Lantern (the Markdown parser the document view
# paints), RapidJSON (the dock layout's files), stb_truetype
# (the glyph rasterizer) and hamr's C++ test library for the suite.
set(WISP_HEARTH_COMMIT 25b6b6d08d6a7bcefc3bb7c2afc0979c809ec054) # Hearth 0.16.0 (v0.16.0)
set(WISP_TMATH_COMMIT 82d82e37e89e9b8342f957bb14c7482718e3de61) # tmath after 0.2.1 (the curves and gradients)
set(WISP_LANTERN_COMMIT 99bded0cb4735ae8a5c2d2a8acb982b4ca33191f) # Lantern 0.1.0
set(WISP_RAPIDJSON_COMMIT 24b5e7a8b27f42fa16b96fc70aade9106cf7102f)
set(WISP_STB_COMMIT 6b5799bae8a1fe3792691ef4b72ae26434c3e799)
set(WISP_HAMR_COMMIT bf6027108676679c16a684ef3c5e0ccf2825a85c) # hamr 0.2.1 (v0.2.1)
set(WISP_GLSLANG_TAG 16.0.0) # the shader tools only
# The shader tools' tint: a Dawn release's Linux build.
set(WISP_DAWN_TAG v20261127.173033)
set(WISP_DAWN_ARCHIVE Dawn-e4775a0d00343d02d32daecd45e1eb683224214b-ubuntu-latest-Release.tar.gz)
set(WISP_DAWN_SHA256 84d837340e30063745765624e1176be4c548ab3d77f5ecf912b48dbdcfcdc060)

# A library built with its own CMake (Hearth, tmath), unless the host
# already has its target.
function(wisp_project_of name url commit dir_var)
    if(${dir_var})
        add_subdirectory(${${dir_var}} ${CMAKE_BINARY_DIR}/${name} EXCLUDE_FROM_ALL)
    else()
        FetchContent_Declare(${name} GIT_REPOSITORY ${url} GIT_TAG ${commit})
        FetchContent_MakeAvailable(${name})
    endif()
endfunction()

# Only sources are needed (RapidJSON, stb, hamr, Lantern), so the project's
# own build does not run: SOURCE_SUBDIR names a directory without a
# CMakeLists.txt.
function(wisp_source_of name url commit dir_var out_var)
    if(${dir_var})
        set(${out_var} "${${dir_var}}" PARENT_SCOPE)
        return()
    endif()
    FetchContent_Declare(${name} GIT_REPOSITORY ${url} GIT_TAG ${commit} SOURCE_SUBDIR wisp-headers-only)
    FetchContent_MakeAvailable(${name})
    set(${out_var} "${${name}_SOURCE_DIR}" PARENT_SCOPE)
endfunction()

if(NOT TARGET tmath::tmath)
    wisp_project_of(tmath https://github.com/odd-fish-society/tmath.git ${WISP_TMATH_COMMIT} WISP_TMATH_DIR)
endif()
if(NOT TARGET hearth::app)
    wisp_project_of(hearth https://github.com/odd-fish-society/hearth.git ${WISP_HEARTH_COMMIT} WISP_HEARTH_DIR)
endif()
wisp_source_of(rapidjson https://github.com/Tencent/rapidjson.git ${WISP_RAPIDJSON_COMMIT} WISP_RAPIDJSON_DIR WISP_RAPIDJSON_SOURCE)
wisp_source_of(stb https://github.com/nothings/stb.git ${WISP_STB_COMMIT} WISP_STB_DIR WISP_STB_SOURCE)

# lantern::core and lantern::code - Lantern builds only with Kiln, so its
# libraries Wisp uses (the Markdown parser and the doc model; the code
# tokenizers) are built here from the pinned sources, unless the host
# already has the targets.
if(NOT TARGET lantern::core)
    wisp_source_of(lantern https://github.com/odd-fish-society/lantern.git ${WISP_LANTERN_COMMIT} WISP_LANTERN_DIR WISP_LANTERN_SOURCE)
    file(GLOB WISP_LANTERN_CODE_SOURCES CONFIGURE_DEPENDS "${WISP_LANTERN_SOURCE}/code/src/*.cpp")
    add_library(lantern_code STATIC ${WISP_LANTERN_CODE_SOURCES})
    add_library(lantern::code ALIAS lantern_code)
    target_include_directories(lantern_code PUBLIC "${WISP_LANTERN_SOURCE}/code/include")
    target_compile_features(lantern_code PUBLIC cxx_std_20)
    file(GLOB WISP_LANTERN_SOURCES CONFIGURE_DEPENDS "${WISP_LANTERN_SOURCE}/core/src/*.cpp")
    add_library(lantern_core STATIC ${WISP_LANTERN_SOURCES})
    add_library(lantern::core ALIAS lantern_core)
    target_include_directories(lantern_core PUBLIC "${WISP_LANTERN_SOURCE}/core/include")
    target_include_directories(lantern_core PRIVATE "${WISP_LANTERN_SOURCE}/core/src")
    target_include_directories(lantern_core SYSTEM PRIVATE "${WISP_RAPIDJSON_SOURCE}/include")
    target_link_libraries(lantern_core PRIVATE lantern::code)
    target_compile_features(lantern_core PUBLIC cxx_std_20)
endif()

set(WISP_SANITIZE_FLAGS "")
if(WISP_SANITIZE)
    set(WISP_SANITIZE_FLAGS -fsanitize=${WISP_SANITIZE} -fno-omit-frame-pointer)
endif()

function(wisp_flags target)
    if(PROJECT_IS_TOP_LEVEL AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
    endif()
    if(WISP_SANITIZE_FLAGS)
        target_compile_options(${target} PRIVATE ${WISP_SANITIZE_FLAGS})
        target_link_options(${target} PRIVATE ${WISP_SANITIZE_FLAGS})
    endif()
endfunction()

# wisp::wisp - the UI. The program supplies the renderer (Wisp/Renderer.h),
# the OS windows a torn-out dock window needs (Wisp/Docking/WindowHost.h)
# and Hearth's host functions.
file(GLOB_RECURSE WISP_SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(wisp STATIC ${WISP_SOURCES})
add_library(wisp::wisp ALIAS wisp)
target_include_directories(wisp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_include_directories(wisp SYSTEM PUBLIC "${WISP_RAPIDJSON_SOURCE}/include" PRIVATE "${WISP_STB_SOURCE}")
target_link_libraries(wisp PUBLIC lantern::core lantern::code tmath::tmath hearth::core hearth::platform)
target_precompile_headers(wisp PRIVATE src/Wisp/Pch.h)
if(WISP_DEBUG_TOOLS)
    target_compile_definitions(wisp PUBLIC WISP_DEBUG_TOOLS)
endif()
wisp_flags(wisp)

# wisp::rhi - Wisp drawn through Hearth's GPU layer: RhiRenderer (the UI
# pipelines, the atlas, the textures, each window's staging) and
# RhiFrameClient (a window's UI as one of its presenter's frame clients).
if(WISP_RHI)
    file(GLOB_RECURSE WISP_RHI_SOURCES CONFIGURE_DEPENDS rhi/src/*.cpp)
    add_library(wisp_rhi STATIC ${WISP_RHI_SOURCES})
    add_library(wisp::rhi ALIAS wisp_rhi)
    target_include_directories(wisp_rhi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/rhi/src)
    target_link_libraries(wisp_rhi PUBLIC wisp hearth::rhi)
    wisp_flags(wisp_rhi)
endif()

# wisp::fonts - the house faces built in (JetBrains Mono and TinyIcons): a
# program with no font files of its own adds them. Their arrays are
# generated from fonts/ttf/ (cmake -DMODE=update -P fonts/Embed.cmake);
# wisp_fonts_check compares them.
add_library(wisp_fonts STATIC fonts/src/Wisp/Fonts/HouseFaces.cpp)
add_library(wisp::fonts ALIAS wisp_fonts)
target_include_directories(wisp_fonts PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/fonts/src)
target_link_libraries(wisp_fonts PUBLIC wisp)
wisp_flags(wisp_fonts)
add_custom_target(wisp_fonts_check
    COMMAND ${CMAKE_COMMAND} -DMODE=check -P ${CMAKE_CURRENT_SOURCE_DIR}/fonts/Embed.cmake)

# wisp::im - the immediate-mode layer: code that describes its UI every
# frame, matched to retained widgets (Wisp/Im/Immediate.h).
add_library(wisp_im STATIC im/src/Wisp/Im/Immediate.cpp)
add_library(wisp::im ALIAS wisp_im)
target_include_directories(wisp_im PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/im/src)
target_link_libraries(wisp_im PUBLIC wisp)
wisp_flags(wisp_im)

# wisp::applet - Wisp as a program of its own on hearth::App (the renderer,
# the main window's frame client, the events, the dock's windows, the
# capture script), and wisp_gallery, the sample that shows every widget.
option(WISP_APPLET "Build wisp::applet and wisp_gallery (needs wisp::rhi)" ${WISP_RHI})
if(WISP_APPLET)
    add_library(wisp_applet STATIC applet/src/Wisp/Applet/Applet.cpp)
    add_library(wisp::applet ALIAS wisp_applet)
    target_include_directories(wisp_applet PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/applet/src)
    target_link_libraries(wisp_applet PUBLIC wisp_rhi wisp_fonts hearth::app)
    wisp_flags(wisp_applet)

    add_executable(wisp_gallery gallery/src/main.cpp)
    target_link_libraries(wisp_gallery PRIVATE wisp_applet wisp_im hearth::default_host)
    wisp_flags(wisp_gallery)
endif()

if(WISP_SHADER_TOOLS)
    set(ENABLE_OPT OFF CACHE BOOL "" FORCE)
    set(GLSLANG_TESTS OFF CACHE BOOL "" FORCE)
    set(GLSLANG_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
    set(ENABLE_GLSLANG_BINARIES ON CACHE BOOL "" FORCE)
    if(WISP_GLSLANG_DIR)
        add_subdirectory(${WISP_GLSLANG_DIR} ${CMAKE_BINARY_DIR}/glslang EXCLUDE_FROM_ALL)
    else()
        FetchContent_Declare(glslang GIT_REPOSITORY https://github.com/KhronosGroup/glslang.git GIT_TAG ${WISP_GLSLANG_TAG})
        FetchContent_MakeAvailable(glslang)
    endif()

    if(NOT WISP_TINT)
        set(archive ${CMAKE_BINARY_DIR}/${WISP_DAWN_ARCHIVE})
        file(DOWNLOAD https://github.com/google/dawn/releases/download/${WISP_DAWN_TAG}/${WISP_DAWN_ARCHIVE} ${archive}
            EXPECTED_HASH SHA256=${WISP_DAWN_SHA256})
        if(NOT EXISTS ${CMAKE_BINARY_DIR}/dawn/.complete)
            file(REMOVE_RECURSE ${CMAKE_BINARY_DIR}/dawn)
            file(ARCHIVE_EXTRACT INPUT ${archive} DESTINATION ${CMAKE_BINARY_DIR}/dawn)
            file(TOUCH ${CMAKE_BINARY_DIR}/dawn/.complete)
        endif()
        file(GLOB_RECURSE tint_found ${CMAKE_BINARY_DIR}/dawn/*/bin/tint)
        list(GET tint_found 0 WISP_TINT)
    endif()

    set(WISP_SHADER_NAMES ui_image.frag ui_image.vert ui_rect.frag ui_rect.vert
        ui_roundedbox.frag ui_roundedbox.vert ui_text.frag ui_text.vert)
    set(WISP_SHADER_OUTPUTS "")
    file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/wisp-shaders)
    foreach(shader ${WISP_SHADER_NAMES})
        string(REPLACE "." "_" variable ${shader})
        set(source ${CMAKE_CURRENT_SOURCE_DIR}/rhi/shaders/${shader})
        set(output ${CMAKE_BINARY_DIR}/wisp-shaders/${shader}.h)
        add_custom_command(OUTPUT ${output}
            COMMAND glslang-standalone -V --target-env vulkan1.3 --vn ${variable} -o ${output} ${source}
            DEPENDS ${source} glslang-standalone
            COMMENT "glslang ${shader}")
        # WebGPU's form: the GLSL's WebGPU branch, through tint, its push
        # constants where Hearth's WebGPU device binds them.
        set(web_spirv ${CMAKE_BINARY_DIR}/wisp-shaders/${shader}.web.spv)
        set(wgsl ${CMAKE_BINARY_DIR}/wisp-shaders/${shader}.wgsl)
        set(wgsl_output ${CMAKE_BINARY_DIR}/wisp-shaders/${shader}.wgsl.h)
        add_custom_command(OUTPUT ${wgsl_output}
            COMMAND glslang-standalone -V --target-env vulkan1.1 -DWISP_TARGET_WEBGPU -o ${web_spirv} ${source}
            COMMAND ${WISP_TINT} --format wgsl -o ${wgsl} ${web_spirv}
            COMMAND ${CMAKE_COMMAND} -DWGSL=${wgsl} -DOUTPUT=${wgsl_output} -DNAME=${variable}_wgsl
                -P ${CMAKE_CURRENT_SOURCE_DIR}/rhi/shaders/Wgsl.cmake
            DEPENDS ${source} glslang-standalone ${CMAKE_CURRENT_SOURCE_DIR}/rhi/shaders/Wgsl.cmake
            COMMENT "glslang + tint ${shader}")
        list(APPEND WISP_SHADER_OUTPUTS ${output} ${wgsl_output})
    endforeach()
    add_custom_target(wisp_shaders_check
        COMMAND ${CMAKE_COMMAND} -DGENERATED=${CMAKE_BINARY_DIR}/wisp-shaders
            -DCOMMITTED=${CMAKE_CURRENT_SOURCE_DIR}/rhi/src/Wisp/Rhi/Shaders -DMODE=check
            -P ${CMAKE_CURRENT_SOURCE_DIR}/rhi/shaders/Sync.cmake
        DEPENDS ${WISP_SHADER_OUTPUTS})
    add_custom_target(wisp_shaders_update
        COMMAND ${CMAKE_COMMAND} -DGENERATED=${CMAKE_BINARY_DIR}/wisp-shaders
            -DCOMMITTED=${CMAKE_CURRENT_SOURCE_DIR}/rhi/src/Wisp/Rhi/Shaders -DMODE=update
            -P ${CMAKE_CURRENT_SOURCE_DIR}/rhi/shaders/Sync.cmake
        DEPENDS ${WISP_SHADER_OUTPUTS})
endif()

if(WISP_BUILD_TESTS)
    wisp_source_of(hamr https://github.com/odd-fish-society/hamr.git ${WISP_HAMR_COMMIT} WISP_HAMR_DIR WISP_HAMR_SOURCE)

    add_executable(wisp_tests tests/main.cpp tests/CodeModelTests.cpp tests/ContrastTests.cpp tests/DockModelTests.cpp
        tests/FontCacheTests.cpp tests/GraphTests.cpp tests/ImmediateTests.cpp tests/LayoutTests.cpp tests/CurveModelTests.cpp
        tests/ButtonTests.cpp tests/EditableTextTests.cpp)
    target_include_directories(wisp_tests PRIVATE "${WISP_HAMR_SOURCE}/include")
    target_link_libraries(wisp_tests PRIVATE wisp wisp_im hearth::default_host)
    if(WISP_SANITIZE)
        # The timing checks hold only for an optimised build without one.
        target_compile_definitions(wisp_tests PRIVATE WISP_SANITIZED)
    endif()
    wisp_flags(wisp_tests)

    # wisp::rhi on a device (lavapipe in CI).
    if(WISP_RHI)
        add_executable(wisp_rhi_gpu_tests tests/main.cpp tests/RhiGpuTests.cpp)
        target_include_directories(wisp_rhi_gpu_tests PRIVATE "${WISP_HAMR_SOURCE}/include")
        target_link_libraries(wisp_rhi_gpu_tests PRIVATE wisp_rhi hearth::default_host)
        if(WISP_APPLET)
            # The applet drawing into hearth::App's offscreen image.
            target_sources(wisp_rhi_gpu_tests PRIVATE tests/AppletGpuTests.cpp)
            target_link_libraries(wisp_rhi_gpu_tests PRIVATE wisp_applet wisp_im)
        endif()
        wisp_flags(wisp_rhi_gpu_tests)
    endif()
endif()
