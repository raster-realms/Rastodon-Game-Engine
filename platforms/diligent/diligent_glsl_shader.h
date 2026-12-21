#ifndef REND_BACKENDS_DILIGENT_DILIGENT_GLSL_SHADER_H_
#define REND_BACKENDS_DILIGENT_DILIGENT_GLSL_SHADER_H_

#include <RefCntAutoPtr.hpp>
#include <RenderDevice.h>
#include <Shader.h>

namespace rend {
namespace diligent_backend {

Diligent::RefCntAutoPtr<Diligent::IShader> create_glsl_shader_from_file(
  Diligent::IRenderDevice* device,
  const char* shader_relative_path,
  Diligent::SHADER_TYPE shader_type,
  const Diligent::ShaderMacro* macros = nullptr);

}
}

#endif
