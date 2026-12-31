cmake_minimum_required(VERSION 3.22)
project(keshii LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# GLSL -> SPIR-V, embedded in the binary.
if(ANDROID)
  set(GLSLC ${ANDROID_NDK}/shader-tools/${ANDROID_HOST_TAG}/glslc)
else()
  find_program(GLSLC glslc HINTS $ENV{ANDROID_NDK}/shader-tools/linux-x86_64 /opt/android-sdk/ndk/30.0.16248370/shader-tools/linux-x86_64 REQUIRED)
endif()
file(GLOB SHADERS CONFIGURE_DEPENDS shaders/*.vert shaders/*.frag shaders/*.comp)
file(GLOB SHADER_LIBS CONFIGURE_DEPENDS shaders/*.glsl)
set(GEN ${CMAKE_CURRENT_BINARY_DIR}/gen)
file(MAKE_DIRECTORY ${GEN})
set(TABLE "")
set(OUTS "")
foreach(S ${SHADERS})
  get_filename_component(N ${S} NAME)
  string(REPLACE "." "_" ID ${N})
  add_custom_command(OUTPUT ${GEN}/${N}.inc
    COMMAND ${GLSLC} --target-env=vulkan1.3 -O -mfmt=num -I ${CMAKE_CURRENT_SOURCE_DIR}/shaders ${S} -o ${GEN}/${N}.inc
    DEPENDS ${S} ${SHADER_LIBS} VERBATIM)
  # the lite version stands in where a graphics driver refuses the full one
  add_custom_command(OUTPUT ${GEN}/${N}.lite.inc
    COMMAND ${GLSLC} --target-env=vulkan1.3 -O -DLITE -mfmt=num -I ${CMAKE_CURRENT_SOURCE_DIR}/shaders ${S} -o ${GEN}/${N}.lite.inc
    DEPENDS ${S} ${SHADER_LIBS} VERBATIM)
  # and the plain one where it refuses that as well: colours and light, nothing finer
  add_custom_command(OUTPUT ${GEN}/${N}.plain.inc
    COMMAND ${GLSLC} --target-env=vulkan1.3 -O -DLITE -DPLAIN -mfmt=num -I ${CMAKE_CURRENT_SOURCE_DIR}/shaders ${S} -o ${GEN}/${N}.plain.inc
    DEPENDS ${S} ${SHADER_LIBS} VERBATIM)
  # the last one before nothing at all: shapes and their own colour, with a handful of instructions
  add_custom_command(OUTPUT ${GEN}/${N}.bare.inc
    COMMAND ${GLSLC} --target-env=vulkan1.3 -O -DLITE -DPLAIN -DBARE -mfmt=num -I ${CMAKE_CURRENT_SOURCE_DIR}/shaders ${S} -o ${GEN}/${N}.bare.inc
    DEPENDS ${S} ${SHADER_LIBS} VERBATIM)
  list(APPEND OUTS ${GEN}/${N}.inc ${GEN}/${N}.lite.inc ${GEN}/${N}.plain.inc ${GEN}/${N}.bare.inc)
  string(APPEND TABLE "static const uint32_t k_${ID}[] = {\n#include \"${N}.inc\"\n};\nstatic const uint32_t l_${ID}[] = {\n#include \"${N}.lite.inc\"\n};\nstatic const uint32_t p_${ID}[] = {\n#include \"${N}.plain.inc\"\n};\nstatic const uint32_t b_${ID}[] = {\n#include \"${N}.bare.inc\"\n};\n")
  string(APPEND LOOKUP "    if (!strcmp(n, \"${N}\")) return {k_${ID}, sizeof k_${ID}};\n    if (!strcmp(n, \"lite/${N}\")) return {l_${ID}, sizeof l_${ID}};\n    if (!strcmp(n, \"plain/${N}\")) return {p_${ID}, sizeof p_${ID}};\n    if (!strcmp(n, \"bare/${N}\")) return {b_${ID}, sizeof b_${ID}};\n")
endforeach()
file(GENERATE OUTPUT ${GEN}/shaders.cpp CONTENT "#include <cstring>\n#include \"render/shaders.h\"\n#include \"core/util.h\"\n${TABLE}std::pair<const uint32_t*, size_t> shaderCode(const char* n) {\n${LOOKUP}    fatal(\"no shader %s\", n);\n}\n")
add_custom_target(shaders DEPENDS ${OUTS})
set_source_files_properties(${GEN}/shaders.cpp PROPERTIES OBJECT_DEPENDS "${OUTS}")

file(GLOB SRC CONFIGURE_DEPENDS src/core/*.cpp src/gfx/*.cpp src/render/*.cpp src/sim/*.cpp src/game/*.cpp src/audio/*.cpp src/voice/*.cpp third_party/*.c third_party/openjtalk/*.c)
set_source_files_properties(third_party/stb_vorbis.c PROPERTIES COMPILE_OPTIONS "-w;-O3")
file(GLOB OPENJTALK CONFIGURE_DEPENDS third_party/openjtalk/*.c)
set_source_files_properties(${OPENJTALK} PROPERTIES COMPILE_OPTIONS "-w;-O2" COMPILE_DEFINITIONS "CHARSET_UTF_8")
set_source_files_properties(src/voice/net.cpp PROPERTIES COMPILE_OPTIONS "-O3")
if(ANDROID)
  add_library(keshii SHARED ${SRC} ${GEN}/shaders.cpp src/platform/android_main.cpp)
  target_compile_options(keshii PRIVATE -O3 -flto=thin -fvisibility=hidden -ffunction-sections -fdata-sections -g1)
  if(ANDROID_ABI STREQUAL "arm64-v8a")
    # Snapdragon 8s Gen 4: Cortex-X4 and A720, no SVE exposed
    target_compile_options(keshii PRIVATE -march=armv8.7-a+fp16+dotprod+i8mm+bf16+rcpc -mtune=cortex-x4)
  endif()
  target_link_options(keshii PRIVATE -flto=thin -Wl,--gc-sections -Wl,-z,max-page-size=16384 -Wl,--no-undefined)
  target_link_libraries(keshii PRIVATE android nativewindow log aaudio vulkan z)
else()
  add_executable(keshii_host ${SRC} ${GEN}/shaders.cpp src/platform/host_main.cpp)
  target_link_libraries(keshii_host PRIVATE vulkan z pthread)
  set(T keshii_host)
endif()
if(ANDROID)
  set(T keshii)
endif()
add_dependencies(${T} shaders)
target_include_directories(${T} PRIVATE src ${GEN} third_party/openjtalk)
target_compile_options(${T} PRIVATE -Wall -Wextra -Wno-missing-field-initializers -ffast-math -fno-finite-math-only)
