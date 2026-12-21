if(CMAKE_VERSION VERSION_LESS 3.16)
  message(FATAL_ERROR "Diligent backend requires CMake 3.16 or newer")
endif()

set(CMAKE_CXX_STANDARD 17)

include(FetchContent)

set(DILIGENT_CORE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/DiligentCore)
set(DILIGENT_CORE_MARKER "${DILIGENT_CORE_DIR}/Primitives/src/DebugOutput.cpp")

if(EXISTS "${DILIGENT_CORE_DIR}" AND NOT EXISTS "${DILIGENT_CORE_MARKER}")
  message(STATUS "Removing incomplete DiligentCore checkout at ${DILIGENT_CORE_DIR}")
  file(REMOVE_RECURSE "${DILIGENT_CORE_DIR}")
endif()

set(DILIGENT_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(DILIGENT_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(DILIGENT_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(DILIGENT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(DILIGENT_INSTALL_CORE OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
  DiligentCore
  GIT_REPOSITORY https://github.com/DiligentGraphics/DiligentCore.git
  GIT_TAG        v2.5.6
  GIT_SHALLOW    TRUE
  SOURCE_DIR     ${DILIGENT_CORE_DIR}
)
FetchContent_MakeAvailable(DiligentCore)

if(NOT EXISTS "${DILIGENT_CORE_MARKER}")
  message(FATAL_ERROR
    "DiligentCore fetch failed; expected ${DILIGENT_CORE_MARKER}")
endif()

message(STATUS "DiligentCore available at ${DILIGENT_CORE_DIR}")

add_library(rastodon_rend_diligent STATIC EXCLUDE_FROM_ALL
  ${CMAKE_CURRENT_SOURCE_DIR}/diligent_device.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/diligent_glsl_shader.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/diligent_platf_stub.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/diligent_platform.cpp
  ${CMAKE_SOURCE_DIR}/engine/rend/device.cpp
)

target_link_libraries(rastodon_rend_diligent PUBLIC rastodon_rend)
target_compile_definitions(rastodon_rend_diligent PRIVATE ENV_ENGINE_STATIC=1)
target_compile_definitions(rastodon_rend_diligent PUBLIC REND_HAS_DILIGENT=1)
set_target_properties(rastodon_rend_diligent PROPERTIES CXX_STANDARD 17)

if(WIN32)
  target_include_directories(rastodon_rend_diligent PUBLIC
    ${CMAKE_SOURCE_DIR}/platforms/gles/3rdparty/glew/win/include
  )
  target_link_libraries(rastodon_rend_diligent PUBLIC
    Diligent-BuildSettings
    Diligent-Common
    Diligent-GraphicsEngine
    Diligent-GraphicsEngineOpenGL-static
    Diligent-GraphicsEngineVk-static
    Diligent-GraphicsEngineD3D12-static
    Diligent-GraphicsEngineD3D11-static
    dxgi
    d3d11
    d3d12
    dxguid
  )
  target_compile_definitions(rastodon_rend_diligent PRIVATE PLATFORM_WIN32=1)
elseif(UNIX AND NOT APPLE)
  target_include_directories(rastodon_rend_diligent PUBLIC
    ${CMAKE_SOURCE_DIR}/platforms/gles/3rdparty/glew/lin/include
  )
  target_link_libraries(rastodon_rend_diligent PUBLIC
    Diligent-BuildSettings
    Diligent-GraphicsEngineVk-static
    Diligent-GraphicsEngineOpenGL-static
    X11
  )
  target_compile_definitions(rastodon_rend_diligent PRIVATE PLATFORM_LINUX=1)
endif()

if(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
  target_include_directories(rastodon_rend_diligent PUBLIC
    ${CMAKE_SOURCE_DIR}/platforms/common/3rdparty/SDL2/win/include
  )
  target_compile_definitions(rastodon_rend_diligent PUBLIC ENV_PLATF=200)
elseif(${CMAKE_SYSTEM_NAME} MATCHES "Linux")
  target_include_directories(rastodon_rend_diligent PUBLIC
    ${CMAKE_SOURCE_DIR}/platforms/common/3rdparty/SDL2/lin/include
  )
  target_compile_definitions(rastodon_rend_diligent PUBLIC ENV_PLATF=100)
endif()
