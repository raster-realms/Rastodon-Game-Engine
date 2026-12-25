cmake_minimum_required(VERSION 3.16)

# The engine on OpenGL ES 3: for the browser (WebGL 2, the files of
# platforms/webgl2, built with Emscripten) and for Android phones (the files of
# platforms/android, built with the NDK). The engine takes this in by itself when
# it is configured with one of them.
#
# It gives rastodon_es3 and rastodon_es3_debug. A program links one of them in
# place of rastodon.

project(rastodon_es3_platform CXX)
if (ANDROID)
  enable_language(C) # (the NDK's native_app_glue)
endif()

if (NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 11)
endif()

set(ES3_DIR ${CMAKE_CURRENT_SOURCE_DIR})
set(WEBGL2_DIR ${RASTODON_DIR}/platforms/webgl2)
set(ANDROID_FILES_DIR ${RASTODON_DIR}/platforms/android)

#WHAT EVERY PART SEES
# includes are from the repository's top: <engine/...>, <platforms/...>
add_library(rastodon_es3_common INTERFACE)
# OpenGL ES 3 and nothing more, and no timing of the renderer's steps
target_compile_definitions(rastodon_es3_common INTERFACE ENV_GLES3=1)
if (RASTODON_HAS_DEBUG)
  target_compile_definitions(rastodon_es3_common INTERFACE ENV_HAS_DEBUG=1)
endif()
# (SDL's headers only: web_audio.cpp and android_audio.cpp are the sound)
target_include_directories(rastodon_es3_common INTERFACE
  ${RASTODON_DIR}
  ${RASTODON_DIR}/engine/3rdparty/kuba_zip
  ${RASTODON_DIR}/platforms/common/3rdparty/SDL2/win/include)
if (ANDROID)
  target_include_directories(rastodon_es3_common INTERFACE
    ${ANDROID_FILES_DIR}/include
    ${ANDROID_NDK}/sources/android/native_app_glue)
  target_compile_definitions(rastodon_es3_common INTERFACE ENV_ENGINE_STATIC=1)
  # (a char has a sign, as on every other platform)
  target_compile_options(rastodon_es3_common INTERFACE -fsigned-char)
  # the program's files: its own and the package's (platforms/android/android_files.h)
  target_link_options(rastodon_es3_common INTERFACE
    -Wl,--wrap=fopen -Wl,--wrap=stat -Wl,--wrap=access
    -Wl,--wrap=opendir -Wl,--wrap=readdir -Wl,--wrap=closedir
    -u ANativeActivity_onCreate -Wl,--gc-sections
    "-Wl,--version-script=${ANDROID_FILES_DIR}/exports.txt")
  target_link_libraries(rastodon_es3_common INTERFACE GLESv3 EGL aaudio android log m)
else()
  target_compile_definitions(rastodon_es3_common INTERFACE ENV_ENGINE_STATIC=1)
  target_link_options(rastodon_es3_common INTERFACE
    -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2
    -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=4GB -sSTACK_SIZE=4MB)
endif()

#REND
# its own sources, for the classes that platforms/gles/common declares
file(GLOB REND_SOURCES CONFIGURE_DEPENDS
  ${ES3_DIR}/*.cpp
  ${ES3_DIR}/shaders/*.cpp
  ${RASTODON_DIR}/engine/rend/*.cpp)

#ENGINE
# the engine's own sources (as it lists them) and its packed files, with the
# browser's or the phone's window, files and sound in place of the desktop's
get_property(ENGINE_SOURCES GLOBAL PROPERTY RASTODON_ENGINE_SOURCES)
list(FILTER ENGINE_SOURCES EXCLUDE REGEX "/platforms/gles/desktop/|/platforms/common/desktop/")
get_property(PACKED_SOURCE GLOBAL PROPERTY RASTODON_PACKED_SOURCE)
set_source_files_properties(${PACKED_SOURCE} PROPERTIES GENERATED TRUE)
if (ANDROID)
  file(GLOB PLATFORM_SOURCES CONFIGURE_DEPENDS ${ANDROID_FILES_DIR}/*.cpp)
  list(APPEND PLATFORM_SOURCES
    ${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c)
  set_source_files_properties(${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c
    PROPERTIES COMPILE_DEFINITIONS ANativeActivity_onCreate=rastodon_glue_on_create)
else()
  file(GLOB PLATFORM_SOURCES CONFIGURE_DEPENDS ${WEBGL2_DIR}/*.cpp)
endif()
# (the text and file calls, the same in both)
list(APPEND PLATFORM_SOURCES ${RASTODON_DIR}/platforms/common/posix/platfdef.cpp)

foreach(MODE "" _debug)
  add_library(rastodon_rend_es3${MODE} STATIC EXCLUDE_FROM_ALL ${REND_SOURCES})
  target_link_libraries(rastodon_rend_es3${MODE} PUBLIC rastodon_es3_common)
  add_library(rastodon_es3${MODE} STATIC EXCLUDE_FROM_ALL
    ${ENGINE_SOURCES} ${PACKED_SOURCE} ${PLATFORM_SOURCES})
  add_dependencies(rastodon_es3${MODE} engine_packed_files)
  target_link_libraries(rastodon_es3${MODE} PUBLIC rastodon_rend_es3${MODE})
endforeach()
target_compile_definitions(rastodon_rend_es3_debug PUBLIC ENV_MODE_DEBUG=1)
