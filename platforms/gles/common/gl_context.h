#ifndef REND_BACKENDS_GL_GL_CONTEXT_H_
#define REND_BACKENDS_GL_GL_CONTEXT_H_

#include <engine/rend/context.h>
#include <engine/rend/device.h>

namespace rend {
namespace gl_backend {

class gl_context : public context_ifc
{
public:
  BufferHandle create_buffer(buffer_target target,
                             buffer_usage usage,
                             _size size,
                             const void* data) override;
  void delete_buffers(uint32 count, BufferHandle* handles) override;
  void bind_buffer(buffer_target target, BufferHandle buffer) override;
  void buffer_data(buffer_target target,
                   _size size,
                   const void* data,
                   buffer_usage usage) override;
  void buffer_sub_data(buffer_target target,
                       _size offset,
                       _size size,
                       const void* data) override;

  VertexLayoutHandle create_vertex_layout() override;
  void delete_vertex_layouts(uint32 count, VertexLayoutHandle* handles) override;
  void bind_vertex_layout(VertexLayoutHandle layout) override;
  void vertex_attrib_pointer(uint32 location,
                             uint32 size,
                             attribute_type type,
                             bool normalized,
                             uint32 stride,
                             _size offset) override;
  void enable_vertex_attrib_array(uint32 location) override;
  void vertex_attrib_divisor(uint32 location, uint32 divisor) override;

  void draw_arrays(primitive_type mode, int32 first, int32 count) override;
  void draw_elements(primitive_type mode,
                     int32 count,
                     index_type indexType,
                     const void* indices) override;
  void draw_arrays_instanced(primitive_type mode,
                             int32 first,
                             int32 count,
                             int32 instanceCount) override;
  void draw_elements_instanced(primitive_type mode,
                               int32 count,
                               index_type indexType,
                               const void* indices,
                               int32 instanceCount) override;

  void disable_vertex_attrib_array(uint32 location) override;

  void set_viewport(const viewport& vp) override;
  void set_depth_test(bool enabled) override;
  void set_depth_func(depth_func func) override;
  void set_depth_mask(bool enabled) override;
  void set_blend(bool enabled) override;
  void set_blend_func(blend_factor src, blend_factor dst) override;
  void set_blend_func_separate(blend_factor srcColor,
                               blend_factor dstColor,
                               blend_factor srcAlpha,
                               blend_factor dstAlpha) override;
  void set_blend_color(float r, float g, float b, float a) override;
  void set_cull_face(bool enabled) override;
  void set_cull_mode(cull_mode mode) override;
  void set_clear_color(float r, float g, float b, float a) override;
  void set_clear_depth(float depth) override;
  void set_color_mask(bool r, bool g, bool b, bool a) override;
  void set_color_mask_draw_buffer(uint32 index,
                                  bool r,
                                  bool g,
                                  bool b,
                                  bool a) override;
  void set_polygon_offset(bool enabled, float factor, float units) override;
  void clear_depth() override;
  void clear_color_buffer() override;
  void clear_color_draw_buffer(uint32 index,
                               float r,
                               float g,
                               float b,
                               float a) override;
  void clear_color_and_depth() override;

  void get_viewport(int viewport[4]) override;
  bool depth_test_enabled() override;
  bool blend_enabled() override;
  bool cull_face_enabled() override;
  bool read_window_pixels(int32 width,
                          int32 height,
                          uint32 rowAlignment,
                          uint8* bgrOut) override;
  void active_texture(uint32 unit) override;
  void bind_texture_2d(TextureHandle texture) override;
  depth_format shadow_depth_format() const override;
  void set_line_width(float width) override;
  void set_point_size(float size) override;
};

class gl_device : public device_ifc
{
public:
  gl_device();
  ~gl_device() override;

  void finish() override;
  const char* info(device_info what) override;
  context_ifc* immediate_context() override;
  texture_3d_ifc* create_texture_3d() override;

private:
  gl_context m_context;
};

void init_device();

}
}

#endif
