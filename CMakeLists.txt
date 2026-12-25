cmake_minimum_required(VERSION 3.16)

# The Rastodon engine and its platforms. Built on its own, or taken in by a
# game or the GDK with add_subdirectory(<this folder> rastodon). It gives:
#
#   rastodon, rastodon_debug   the engine (GLES), static; link one of them
#   rastodon_rend_gl[_debug]   the GL backend, linked by the engine
#   shader_tool, shaders       the GLSL made from the Slang shaders
#   rastodon_dll               the engine as one dynamic library (not built by default)
#   rastodon_es3[_debug]       the engine for the browser or an Android phone, in
#                              place of rastodon (configured with Emscripten or the NDK)
#
# and, for who takes it in: RASTODON_DIR, RASTODON_PACKED_SOURCE,
# RASTODON_RUNTIME_DLLS and rastodon_copy_runtime_dlls(<target>).

project(rastodon CXX)

if (NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 11)
endif()

set(RASTODON_DIR ${CMAKE_CURRENT_SOURCE_DIR})
# the data folders of a game with Slang shaders of its own, made with the engine's
set(RASTODON_SHADER_DATA_DIRS "${RASTODON_SHADER_DATA_DIRS}" CACHE STRING
  "Data folders of games whose .slang shaders are made into GLSL as well")

if (${CMAKE_SYSTEM_NAME} MATCHES "Windows")
  set(RASTODON_OS win)
elseif (${CMAKE_SYSTEM_NAME} MATCHES "Linux")
  set(RASTODON_OS lin)
endif()

# OFF: the timing of a frame's steps is not compiled at all
option(RASTODON_PROFILING "Compile the profiling in" ON)
# ON: the engine counts its shared objects (m_count_SP, engine/memory/pointers.h),
# in the release engine too
option(RASTODON_HAS_DEBUG "Compile the debugging counters in" OFF)

#WHAT EVERY PART SEES
# includes are from the repository's top: <engine/...>, <platforms/...>
add_library(rastodon_rend INTERFACE)
target_include_directories(rastodon_rend INTERFACE
  ${RASTODON_DIR}
  ${RASTODON_DIR}/engine/3rdparty/kuba_zip)
if (RASTODON_PROFILING)
  target_compile_definitions(rastodon_rend INTERFACE ENV_HAS_PROFILING=1)
endif()
if (RASTODON_HAS_DEBUG)
  target_compile_definitions(rastodon_rend INTERFACE ENV_HAS_DEBUG=1)
endif()
if (RASTODON_OS STREQUAL "win")
  target_include_directories(rastodon_rend INTERFACE
    ${RASTODON_DIR}/platforms/common/3rdparty/SDL2/win/include
    ${RASTODON_DIR}/platforms/gles/3rdparty/glew/win/include
    ${RASTODON_DIR}/engine/3rdparty/dirent)
endif()

# the libraries of the system and the platform a program with the engine links
add_library(rastodon_system_libs INTERFACE)
if (RASTODON_OS STREQUAL "win")
  target_link_libraries(rastodon_system_libs INTERFACE
    ${RASTODON_DIR}/platforms/gles/3rdparty/glew/win/lib/x64/glew.lib
    ${RASTODON_DIR}/platforms/common/3rdparty/SDL2/win/lib/x64/SDL2.lib
    opengl32)
  set(RASTODON_RUNTIME_DLLS
    ${RASTODON_DIR}/platforms/common/3rdparty/SDL2/win/lib/x64/SDL2.dll
    ${RASTODON_DIR}/platforms/gles/3rdparty/glew/win/bin/x64/glew32.dll)
else()
  target_link_libraries(rastodon_system_libs INTERFACE
    -lGL -lGLEW -lSDL2 -lm -lpthread -lpulse-simple -lpulse)
  set(RASTODON_RUNTIME_DLLS)
endif()

#REND (OpenGL)
file(GLOB REND_GL_SOURCES
  ${RASTODON_DIR}/platforms/gles/common/*.cpp
  ${RASTODON_DIR}/platforms/gles/common/shaders/*.cpp
  ${RASTODON_DIR}/engine/rend/*.cpp)
foreach(REND rastodon_rend_gl rastodon_rend_gl_debug)
  add_library(${REND} STATIC ${REND_GL_SOURCES})
  target_link_libraries(${REND} PUBLIC rastodon_rend)
  target_compile_definitions(${REND} PRIVATE ENV_ENGINE_STATIC=1)
  if (MSVC)
    target_compile_options(${REND} PRIVATE /FS)
  endif()
endforeach()
target_compile_definitions(rastodon_rend_gl_debug PUBLIC ENV_MODE_DEBUG=1)

#SHADERS
# The .slang files are the sources of the shaders. What the GL backend reads is
# made from them, and lies beside them in the repository: only who changes a
# shader needs the Slang compiler (github.com/shader-slang/slang, unpacked to
# <build>/_deps/slang, or -DSLANGC=...).
add_executable(shader_tool ${RASTODON_DIR}/platforms/common/slang/shader_tool.cpp)
set_target_properties(shader_tool PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
if (RASTODON_OS STREQUAL "lin")
  target_link_libraries(shader_tool -lpthread)
endif()
# (the tool is a program of the desktop: the browser's and the phones' builds use
# the shaders as they were made last)
if (EMSCRIPTEN OR ANDROID)
  set(SLANGC OFF)
else()
  find_program(SLANGC slangc HINTS ${CMAKE_BINARY_DIR}/_deps/slang/bin)
endif()
set(GLES_DATA_DIR ${RASTODON_DIR}/platforms/gles/data)
set(SLANG_GLOBS ${GLES_DATA_DIR}/*.slang)
foreach(DIR ${RASTODON_SHADER_DATA_DIRS})
  list(APPEND SLANG_GLOBS ${DIR}/*.slang)
endforeach()
file(GLOB_RECURSE SLANG_SOURCES CONFIGURE_DEPENDS ${SLANG_GLOBS})
set(SHADERS_STAMP ${CMAKE_CURRENT_BINARY_DIR}/shaders.stamp)
if (SLANGC)
  add_custom_command(
    OUTPUT ${SHADERS_STAMP}
    COMMAND shader_tool ${SLANGC} ${GLES_DATA_DIR} ${RASTODON_SHADER_DATA_DIRS}
    COMMAND ${CMAKE_COMMAND} -E touch ${SHADERS_STAMP}
    DEPENDS shader_tool ${SLANG_SOURCES}
    VERBATIM)
  add_custom_target(shaders DEPENDS ${SHADERS_STAMP})
else()
  message(STATUS "slangc not found; the shaders are used as they were made last")
  add_custom_target(shaders)
endif()

#THE ENGINE'S FILES
# What the engine needs is packed into it, see engine/platf/packed_files.h:
# from the GLES platform its shaders, pipelines and the assets it starts with,
# from the engine's resources what any platform uses. A game's data folder can
# have a file of the same name: that one is used instead.
file(GLOB_RECURSE ENGINE_PACKED CONFIGURE_DEPENDS RELATIVE ${GLES_DATA_DIR}
  ${GLES_DATA_DIR}/shaders/common/*
  ${GLES_DATA_DIR}/shaders/pipelines/deferred/*)
list(FILTER ENGINE_PACKED EXCLUDE REGEX "\\.slang$")
list(APPEND ENGINE_PACKED
  engine_bootstrap_assets.json
  pipelines/simple.json
  pipelines/deferred.json)
list(TRANSFORM ENGINE_PACKED PREPEND ${GLES_DATA_DIR}/ OUTPUT_VARIABLE ENGINE_PACKED_PATHS)
set(ENGINE_RESOURCES ${RASTODON_DIR}/engine/resources)
foreach(RESOURCE textures/debug_icons.png textures/white.png ui/test.json)
  list(APPEND ENGINE_PACKED ${RESOURCE}=${ENGINE_RESOURCES}/${RESOURCE})
  list(APPEND ENGINE_PACKED_PATHS ${ENGINE_RESOURCES}/${RESOURCE})
endforeach()
list(APPEND ENGINE_PACKED test.ttf=${ENGINE_RESOURCES}/default_font.ttf)
list(APPEND ENGINE_PACKED_PATHS ${ENGINE_RESOURCES}/default_font.ttf)
string(REPLACE ";" "|" ENGINE_PACKED "${ENGINE_PACKED}")
set(RASTODON_PACKED_SOURCE ${CMAKE_CURRENT_BINARY_DIR}/engine_packed_files.cpp)
add_custom_command(
  OUTPUT ${RASTODON_PACKED_SOURCE}
  COMMAND ${CMAKE_COMMAND} "-DFROM=${GLES_DATA_DIR}" "-DFILES=${ENGINE_PACKED}" "-DOUT=${RASTODON_PACKED_SOURCE}"
    -P ${RASTODON_DIR}/engine/platf/pack_files.cmake
  DEPENDS ${ENGINE_PACKED_PATHS} ${RASTODON_DIR}/engine/platf/pack_files.cmake
  VERBATIM)
add_custom_target(engine_packed_files DEPENDS ${RASTODON_PACKED_SOURCE})
add_dependencies(engine_packed_files shaders)

#ENGINE LIBRARY
file(GLOB ENGINE_SOURCES
  ${RASTODON_DIR}/engine/3rdparty/jsmn/*.cpp
  ${RASTODON_DIR}/engine/3rdparty/kuba_zip/zip.cpp
  ${RASTODON_DIR}/engine/memory/*.cpp
  ${RASTODON_DIR}/engine/math/*.cpp
  ${RASTODON_DIR}/engine/algo/*.cpp
  ${RASTODON_DIR}/engine/graphs/*.cpp
  ${RASTODON_DIR}/engine/structs/*.cpp
  ${RASTODON_DIR}/engine/platf/*.cpp
  ${RASTODON_DIR}/engine/sound/*.cpp
  ${RASTODON_DIR}/engine/geom/*.cpp
  ${RASTODON_DIR}/engine/geom/*/*.cpp
  ${RASTODON_DIR}/engine/geom/*/*/*.cpp
  ${RASTODON_DIR}/engine/geom/*/*/*/*.cpp
  ${RASTODON_DIR}/engine/physics/*.cpp
  ${RASTODON_DIR}/engine/physics/*/*.cpp
  ${RASTODON_DIR}/engine/input/*.cpp
  ${RASTODON_DIR}/engine/ui/*.cpp
  ${RASTODON_DIR}/engine/scene/*.cpp
  ${RASTODON_DIR}/engine/scene/*/*.cpp
  ${RASTODON_DIR}/engine/scene/*/*/*.cpp
  ${RASTODON_DIR}/engine/scene/*/*/*/*.cpp
  ${RASTODON_DIR}/engine/data/*.cpp
  ${RASTODON_DIR}/engine/data/*/*.cpp
  ${RASTODON_DIR}/engine/data/*/*/*.cpp
  ${RASTODON_DIR}/engine/game/*.cpp
  ${RASTODON_DIR}/engine/game/*/*.cpp
  ${RASTODON_DIR}/platforms/common/desktop/*.cpp
  ${RASTODON_DIR}/platforms/gles/passes/*.cpp
  ${RASTODON_DIR}/platforms/gles/desktop/*.cpp
  ${RASTODON_DIR}/engine/*.cpp)
# for a renderer of its own outside the engine: what the engine is made of
# (with the desktop's files, and the GL platform's passes and window), and the files packed into it
set_property(GLOBAL PROPERTY RASTODON_ENGINE_SOURCES "${ENGINE_SOURCES}")
set_property(GLOBAL PROPERTY RASTODON_PACKED_SOURCE "${RASTODON_PACKED_SOURCE}")
add_library(rastodon STATIC ${ENGINE_SOURCES} ${RASTODON_PACKED_SOURCE})
add_library(rastodon_debug STATIC ${ENGINE_SOURCES} ${RASTODON_PACKED_SOURCE})
foreach(ENGINE rastodon rastodon_debug)
  add_dependencies(${ENGINE} engine_packed_files)
  # see engine/dll.h
  target_compile_definitions(${ENGINE} PUBLIC ENV_ENGINE_STATIC=1)
  target_link_libraries(${ENGINE} PUBLIC rastodon_system_libs)
endforeach()
target_compile_definitions(rastodon_debug PUBLIC ENV_MODE_DEBUG=1)
target_link_libraries(rastodon PUBLIC rastodon_rend_gl)
target_link_libraries(rastodon_debug PUBLIC rastodon_rend_gl_debug)

#ENGINE, as a dynamic library (rend is linked into it)
# It is made of the same objects as the static one. Nothing links it now: the
# GDK and the games link the engine statically.
add_library(rastodon_dll SHARED EXCLUDE_FROM_ALL
  $<TARGET_OBJECTS:rastodon_debug>
  $<TARGET_OBJECTS:rastodon_rend_gl_debug>)
set_target_properties(rastodon_dll PROPERTIES
  OUTPUT_NAME rastodon
  ARCHIVE_OUTPUT_NAME rastodon_dll
  LINKER_LANGUAGE CXX
  WINDOWS_EXPORT_ALL_SYMBOLS ON)
target_link_libraries(rastodon_dll PUBLIC rastodon_rend rastodon_system_libs)
target_compile_definitions(rastodon_dll PUBLIC ENV_MODE_DEBUG=1)
if (RASTODON_OS STREQUAL "lin")
  set_target_properties(rastodon_debug rastodon_rend_gl_debug PROPERTIES
    POSITION_INDEPENDENT_CODE ON)
endif()

#THE DLLS BESIDE A PROGRAM (Windows)
# copies what a program needs at run time from the platforms next to it, after
# it is built
# (the list is kept globally: the function is called from anywhere)
set_property(GLOBAL PROPERTY RASTODON_RUNTIME_DLLS "${RASTODON_RUNTIME_DLLS}")
function(rastodon_copy_runtime_dlls TARGET_NAME)
  get_property(DLLS GLOBAL PROPERTY RASTODON_RUNTIME_DLLS)
  if (DLLS)
    add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different ${DLLS} $<TARGET_FILE_DIR:${TARGET_NAME}>
      VERBATIM)
  endif()
endfunction()

#THE BROWSER AND ANDROID
# there the engine draws with OpenGL ES 3, and the desktop's isn't built
if (EMSCRIPTEN OR ANDROID)
  set_target_properties(rastodon rastodon_debug rastodon_rend_gl rastodon_rend_gl_debug shader_tool
    PROPERTIES EXCLUDE_FROM_ALL ON)
  add_subdirectory(platforms/gles/es3)
endif()

# for who takes the engine in
get_directory_property(RASTODON_PARENT PARENT_DIRECTORY)
if (RASTODON_PARENT)
  set(RASTODON_DIR ${RASTODON_DIR} PARENT_SCOPE)
  set(RASTODON_PACKED_SOURCE ${RASTODON_PACKED_SOURCE} PARENT_SCOPE)
  set(RASTODON_RUNTIME_DLLS "${RASTODON_RUNTIME_DLLS}" PARENT_SCOPE)
endif()
