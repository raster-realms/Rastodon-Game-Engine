#ifndef REND_PIPELINE_H_
#define REND_PIPELINE_H_

#include "./types.h"
#include "engine/math.h"

namespace rend {

class texture_ifc;

class uniform_binder_ifc
{
public:
  virtual ~uniform_binder_ifc() {}

  virtual _size uniform_location(const char* name) = 0;
  virtual void uniform1i(_size location, int value) = 0;
  virtual void uniform1f(_size location, float value) = 0;
  virtual void uniform2f(_size location, float x, float y) = 0;
  virtual void uniform3f(_size location, const math::vec3& vec) = 0;
  virtual void uniform4f(_size location, const math::vec4& vec) = 0;
  virtual void uniform9f(_size location, const math::mat3& mat, bool transposed) = 0;
  virtual void uniform16f(_size location, const math::mat4& mat, bool transposed) = 0;
  virtual void bind_texture(_size location, texture_ifc* texture, int unit) = 0;
  virtual void bind_texture(_size location, TextureHandle texture, int unit) = 0;
};

class pipeline_ifc
{
public:
  virtual ~pipeline_ifc() {}

  virtual PipelineHandle handle() const = 0;
  virtual void bind() = 0;
  virtual uniform_binder_ifc* uniforms() = 0;
  virtual void bind_render_uniforms(const math::mat4& projection,
                                    const math::mat4& view,
                                    const math::vec3& campos,
                                    const math::vec4& viewport) = 0;
  virtual void bind_clock() = 0;
  virtual bool reload() = 0;
};

class shader_module_ifc
{
public:
  virtual ~shader_module_ifc() {}

  virtual ShaderModuleHandle handle() const = 0;
  virtual shader_stage stage() const = 0;
  virtual bool reload() = 0;
};

}

#endif
