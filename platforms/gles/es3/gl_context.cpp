#include <platforms/gles/common/gl_context.h>

#include <platforms/gles/common/texture_3d.h>

#include <GL/glew.h>


#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>

// the color mask of one draw buffer: in WebGL an extension Emscripten doesn't
// have; without it, buffer 0's mask is for all of them
EM_JS(void, web_color_mask, (int index, int r, int g, int b, int a), {
  if (GLctx.colorMasks === undefined) {
    GLctx.colorMasks = GLctx.getExtension("OES_draw_buffers_indexed");
  }
  if (GLctx.colorMasks) {
    GLctx.colorMasks.colorMaskiOES(index, !!r, !!g, !!b, !!a);
  } else if (index === 0) {
    GLctx.colorMask(!!r, !!g, !!b, !!a);
  }
});
#else
static void
web_color_mask(int index, int r, int g, int b, int a)
{
  // (in OpenGL ES from 3.2 on; before it, as above)
  static int version = 0;
  if (version == 0) {
    GLint major = 0, minor = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    version = major * 10 + minor;
  }
  if (version >= 32) {
    glColorMaski((GLuint)index, r != 0, g != 0, b != 0, a != 0);
  } else if (index == 0) {
    glColorMask(r != 0, g != 0, b != 0, a != 0);
  }
}
#endif

namespace rend {
namespace gl_backend {

static GLenum
to_gl_buffer_target(buffer_target target)
{
  return target == buffer_target::BUFTARGET_INDEX ? GL_ELEMENT_ARRAY_BUFFER : GL_ARRAY_BUFFER;
}

static GLenum
to_gl_usage(buffer_usage usage)
{
  switch (usage) {
    case buffer_usage::BUFUSAGE_STATIC:
      return GL_STATIC_DRAW;
    case buffer_usage::BUFUSAGE_STREAM:
      return GL_STREAM_DRAW;
    case buffer_usage::BUFUSAGE_DYNAMIC:
      return GL_DYNAMIC_DRAW;
  }
  return GL_STATIC_DRAW;
}

static GLenum
to_gl_primitive(primitive_type mode)
{
  switch (mode) {
    case primitive_type::PRIM_TRIANGLES:
      return GL_TRIANGLES;
    case primitive_type::PRIM_TRIANGLE_STRIP:
      return GL_TRIANGLE_STRIP;
    case primitive_type::PRIM_LINES:
      return GL_LINES;
    case primitive_type::PRIM_POINTS:
      return GL_POINTS;
  }
  return GL_TRIANGLES;
}

static GLenum
to_gl_depth_func(depth_func func)
{
  switch (func) {
    case depth_func::DEPTHFUNC_NEVER:
      return GL_NEVER;
    case depth_func::DEPTHFUNC_LESS:
      return GL_LESS;
    case depth_func::DEPTHFUNC_LEQUAL:
      return GL_LEQUAL;
    case depth_func::DEPTHFUNC_EQUAL:
      return GL_EQUAL;
    case depth_func::DEPTHFUNC_GREATER:
      return GL_GREATER;
    case depth_func::DEPTHFUNC_ALWAYS:
      return GL_ALWAYS;
  }
  return GL_LESS;
}

static GLenum
to_gl_blend(blend_factor factor)
{
  switch (factor) {
    case blend_factor::BLEND_ZERO:
      return GL_ZERO;
    case blend_factor::BLEND_ONE:
      return GL_ONE;
    case blend_factor::BLEND_SRC_ALPHA:
      return GL_SRC_ALPHA;
    case blend_factor::BLEND_ONE_MINUS_SRC_ALPHA:
      return GL_ONE_MINUS_SRC_ALPHA;
    case blend_factor::BLEND_CONSTANT_COLOR:
      return GL_CONSTANT_COLOR;
  }
  return GL_ONE;
}

static GLenum
to_gl_cull(cull_mode mode)
{
  switch (mode) {
    case cull_mode::CULL_NONE:
      return GL_BACK;
    case cull_mode::CULL_BACK:
      return GL_BACK;
    case cull_mode::CULL_FRONT:
      return GL_FRONT;
  }
  return GL_BACK;
}

BufferHandle
gl_context::create_buffer(buffer_target target,
                          buffer_usage usage,
                          _size size,
                          const void* data)
{
  GLuint id = 0;
  glGenBuffers(1, &id);
  glBindBuffer(to_gl_buffer_target(target), id);
  glBufferData(to_gl_buffer_target(target), size, data, to_gl_usage(usage));
  return id;
}

void
gl_context::delete_buffers(uint32 count, BufferHandle* handles)
{
  if (count == 0 || handles == NULL) {
    return;
  }
  glDeleteBuffers(count, handles);
}

void
gl_context::bind_buffer(buffer_target target, BufferHandle buffer)
{
  glBindBuffer(to_gl_buffer_target(target), buffer);
}

void
gl_context::buffer_data(buffer_target target,
                        _size size,
                        const void* data,
                        buffer_usage usage)
{
  glBufferData(to_gl_buffer_target(target), size, data, to_gl_usage(usage));
}

void
gl_context::buffer_sub_data(buffer_target target,
                            _size offset,
                            _size size,
                            const void* data)
{
  glBufferSubData(to_gl_buffer_target(target), offset, size, data);
}

VertexLayoutHandle
gl_context::create_vertex_layout()
{
  GLuint id = 0;
  glGenVertexArrays(1, &id);
  return id;
}

void
gl_context::delete_vertex_layouts(uint32 count, VertexLayoutHandle* handles)
{
  if (count == 0 || handles == NULL) {
    return;
  }
  glDeleteVertexArrays(count, handles);
}

void
gl_context::bind_vertex_layout(VertexLayoutHandle layout)
{
  glBindVertexArray(layout);
}

void
gl_context::vertex_attrib_pointer(uint32 location,
                                  uint32 size,
                                  attribute_type type,
                                  bool normalized,
                                  uint32 stride,
                                  _size offset)
{
  GLenum glType = GL_FLOAT;
  if (type == attribute_type::ATTRTYPE_FLOAT) {
    glType = GL_FLOAT;
  }
  glVertexAttribPointer(
    location, size, glType, normalized ? GL_TRUE : GL_FALSE, stride, (void*)offset);
}

void
gl_context::enable_vertex_attrib_array(uint32 location)
{
  glEnableVertexAttribArray(location);
}

void
gl_context::vertex_attrib_divisor(uint32 location, uint32 divisor)
{
  glVertexAttribDivisor(location, divisor);
}

void
gl_context::draw_arrays(primitive_type mode, int32 first, int32 count)
{
  glDrawArrays(to_gl_primitive(mode), first, count);
}

void
gl_context::draw_elements(primitive_type mode,
                          int32 count,
                          index_type indexType,
                          const void* indices)
{
  GLenum type = indexType == index_type::INDEXTYPE_UINT32 ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT;
  glDrawElements(to_gl_primitive(mode), count, type, indices);
}

void
gl_context::draw_arrays_instanced(primitive_type mode,
                                  int32 first,
                                  int32 count,
                                  int32 instanceCount)
{
  glDrawArraysInstanced(to_gl_primitive(mode), first, count, instanceCount);
}

void
gl_context::draw_elements_instanced(primitive_type mode,
                                      int32 count,
                                      index_type indexType,
                                      const void* indices,
                                      int32 instanceCount)
{
  GLenum type = indexType == index_type::INDEXTYPE_UINT32 ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT;
  glDrawElementsInstanced(
    to_gl_primitive(mode), count, type, indices, instanceCount);
}

void
gl_context::disable_vertex_attrib_array(uint32 location)
{
  glDisableVertexAttribArray(location);
}

void
gl_context::set_viewport(const viewport& vp)
{
  glViewport(vp.x, vp.y, vp.width, vp.height);
}

void
gl_context::set_depth_test(bool enabled)
{
  if (enabled) {
    glEnable(GL_DEPTH_TEST);
  } else {
    glDisable(GL_DEPTH_TEST);
  }
}

void
gl_context::set_depth_func(depth_func func)
{
  glDepthFunc(to_gl_depth_func(func));
}

void
gl_context::set_depth_mask(bool enabled)
{
  glDepthMask(enabled ? GL_TRUE : GL_FALSE);
}

void
gl_context::set_blend(bool enabled)
{
  if (enabled) {
    glEnable(GL_BLEND);
  } else {
    glDisable(GL_BLEND);
  }
}

void
gl_context::set_blend_func(blend_factor src, blend_factor dst)
{
  glBlendFunc(to_gl_blend(src), to_gl_blend(dst));
}

void
gl_context::set_blend_func_separate(blend_factor srcColor,
                                    blend_factor dstColor,
                                    blend_factor srcAlpha,
                                    blend_factor dstAlpha)
{
  glBlendFuncSeparate(to_gl_blend(srcColor),
                      to_gl_blend(dstColor),
                      to_gl_blend(srcAlpha),
                      to_gl_blend(dstAlpha));
}

void
gl_context::set_blend_color(float r, float g, float b, float a)
{
  glBlendColor(r, g, b, a);
}

void
gl_context::set_cull_face(bool enabled)
{
  if (enabled) {
    glEnable(GL_CULL_FACE);
  } else {
    glDisable(GL_CULL_FACE);
  }
}

void
gl_context::set_cull_mode(cull_mode mode)
{
  if (mode == cull_mode::CULL_NONE) {
    glDisable(GL_CULL_FACE);
    return;
  }
  glEnable(GL_CULL_FACE);
  glCullFace(to_gl_cull(mode));
}

void
gl_context::set_clear_color(float r, float g, float b, float a)
{
  glClearColor(r, g, b, a);
}

void
gl_context::set_clear_depth(float depth)
{
  glClearDepthf(depth);
}

void
gl_context::set_color_mask(bool r, bool g, bool b, bool a)
{
  glColorMask(r ? GL_TRUE : GL_FALSE,
              g ? GL_TRUE : GL_FALSE,
              b ? GL_TRUE : GL_FALSE,
              a ? GL_TRUE : GL_FALSE);
}

void
gl_context::set_color_mask_draw_buffer(uint32 index,
                                       bool r,
                                       bool g,
                                       bool b,
                                       bool a)
{
  web_color_mask((int)index, r, g, b, a);
}

void
gl_context::set_polygon_offset(bool enabled, float factor, float units)
{
  if (enabled) {
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(factor, units);
  } else {
    glDisable(GL_POLYGON_OFFSET_FILL);
  }
}

void
gl_context::clear_depth()
{
  glClear(GL_DEPTH_BUFFER_BIT);
}

void
gl_context::clear_color_buffer()
{
  glClear(GL_COLOR_BUFFER_BIT);
}

void
gl_context::clear_color_draw_buffer(uint32 index,
                                    float r,
                                    float g,
                                    float b,
                                    float a)
{
  const float clearColor[4] = { r, g, b, a };
  glClearBufferfv(GL_COLOR, index, clearColor);
}

void
gl_context::clear_color_and_depth()
{
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void
gl_context::get_viewport(int viewport[4])
{
  glGetIntegerv(GL_VIEWPORT, viewport);
}

bool
gl_context::depth_test_enabled()
{
  return glIsEnabled(GL_DEPTH_TEST) == GL_TRUE;
}

bool
gl_context::blend_enabled()
{
  return glIsEnabled(GL_BLEND) == GL_TRUE;
}

bool
gl_context::cull_face_enabled()
{
  return glIsEnabled(GL_CULL_FACE) == GL_TRUE;
}

bool
gl_context::read_window_pixels(int32 width,
                               int32 height,
                               uint32 rowAlignment,
                               uint8* bgrOut)
{
  if (bgrOut == NULL || width <= 0 || height <= 0) {
    return false;
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glReadBuffer(GL_BACK);
  glPixelStorei(GL_PACK_ALIGNMENT, (GLint)rowAlignment);
  // (only RGBA is read here)
  uint8* rgba = new uint8[(_size)width * (_size)height * 4];
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
  const _size align = rowAlignment > 0 ? rowAlignment : 1;
  const _size row = ((_size)width * 3 + align - 1) / align * align;
  for (int32 y = 0; y < height; ++y) {
    for (int32 x = 0; x < width; ++x) {
      const uint8* from = rgba + ((_size)y * width + x) * 4;
      uint8* to = bgrOut + (_size)y * row + (_size)x * 3;
      to[0] = from[2];
      to[1] = from[1];
      to[2] = from[0];
    }
  }
  delete[] rgba;
  return true;
}

void
gl_context::active_texture(uint32 unit)
{
  glActiveTexture(GL_TEXTURE0 + unit);
}

void
gl_context::bind_texture_2d(TextureHandle texture)
{
  glBindTexture(GL_TEXTURE_2D, texture);
}

depth_format
gl_context::shadow_depth_format() const
{
  return { consts::DEPTH_COMPONENT16, consts::UNSIGNED_SHORT };
}

void
gl_context::set_line_width(float width)
{
  glLineWidth(width);
}

void
gl_context::set_point_size(float size)
{
  (void)size; // (the vertex shader gives it: gl_PointSize)
}

gl_device::gl_device()
{
  device_ifc::set_instance(this);
}

gl_device::~gl_device()
{
  if (device_ifc::instance() == this) {
    device_ifc::set_instance(NULL);
  }
}

void
gl_device::finish()
{
  glFinish();
}

const char*
gl_device::info(device_info what)
{
  GLenum name = GL_VENDOR;
  switch (what) {
    case device_info::VENDOR: name = GL_VENDOR; break;
    case device_info::VERSION: name = GL_VERSION; break;
    case device_info::RENDERER: name = GL_RENDERER; break;
    case device_info::SHADING_LANGUAGE: name = GL_SHADING_LANGUAGE_VERSION; break;
  }
  const GLubyte* s = glGetString(name);
  return s != NULL ? (const char*)s : "";
}

context_ifc*
gl_device::immediate_context()
{
  return &m_context;
}

texture_3d_ifc*
gl_device::create_texture_3d()
{
  return new gl::texture_3d();
}

static gl_device* s_gl_device = NULL;

void
init_device()
{
  if (s_gl_device == NULL) {
    s_gl_device = new gl_device();
  }
}

}
}
