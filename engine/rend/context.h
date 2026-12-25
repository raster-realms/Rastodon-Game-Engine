#ifndef REND_CONTEXT_H_
#define REND_CONTEXT_H_

#include "./gl_constants.h"
#include "./types.h"
#include "./buffer.h"
#include "./vertex_layout.h"

namespace rend {

// how a texture keeps depths
struct depth_format
{
  uint32 internal;
  uint32 type;
};

class context_ifc
{
public:
  virtual ~context_ifc() {}

  virtual BufferHandle create_buffer(buffer_target target,
                                     buffer_usage usage,
                                     _size size,
                                     const void* data) = 0;
  virtual void delete_buffers(uint32 count, BufferHandle* handles) = 0;
  virtual void bind_buffer(buffer_target target, BufferHandle buffer) = 0;
  virtual void buffer_data(buffer_target target,
                           _size size,
                           const void* data,
                           buffer_usage usage) = 0;
  virtual void buffer_sub_data(buffer_target target,
                               _size offset,
                               _size size,
                               const void* data) = 0;

  virtual VertexLayoutHandle create_vertex_layout() = 0;
  virtual void delete_vertex_layouts(uint32 count, VertexLayoutHandle* handles) = 0;
  virtual void bind_vertex_layout(VertexLayoutHandle layout) = 0;
  virtual void vertex_attrib_pointer(uint32 location,
                                     uint32 size,
                                     attribute_type type,
                                     bool normalized,
                                     uint32 stride,
                                     _size offset) = 0;
  virtual void enable_vertex_attrib_array(uint32 location) = 0;
  virtual void vertex_attrib_divisor(uint32 location, uint32 divisor) = 0;

  virtual void draw_arrays(primitive_type mode, int32 first, int32 count) = 0;
  virtual void draw_elements(primitive_type mode,
                             int32 count,
                             index_type indexType,
                             const void* indices) = 0;
  virtual void draw_arrays_instanced(primitive_type mode,
                                     int32 first,
                                     int32 count,
                                     int32 instanceCount) = 0;
  virtual void draw_elements_instanced(primitive_type mode,
                                     int32 count,
                                     index_type indexType,
                                     const void* indices,
                                     int32 instanceCount) = 0;

  virtual void disable_vertex_attrib_array(uint32 location) = 0;

  virtual void set_viewport(const viewport& vp) = 0;
  virtual void set_depth_test(bool enabled) = 0;
  virtual void set_depth_func(depth_func func) = 0;
  virtual void set_depth_mask(bool enabled) = 0;
  virtual void set_blend(bool enabled) = 0;
  virtual void set_blend_func(blend_factor src, blend_factor dst) = 0;
  // the colour and the alpha each with their own factors
  virtual void set_blend_func_separate(blend_factor srcColor,
                                       blend_factor dstColor,
                                       blend_factor srcAlpha,
                                       blend_factor dstAlpha) = 0;
  virtual void set_blend_color(float r, float g, float b, float a) = 0;
  virtual void set_cull_face(bool enabled) = 0;
  virtual void set_cull_mode(cull_mode mode) = 0;
  virtual void set_clear_color(float r, float g, float b, float a) = 0;
  virtual void set_clear_depth(float depth) = 0;
  virtual void set_color_mask(bool r, bool g, bool b, bool a) = 0;
  virtual void set_color_mask_draw_buffer(uint32 index,
                                          bool r,
                                          bool g,
                                          bool b,
                                          bool a) = 0;
  virtual void set_polygon_offset(bool enabled, float factor, float units) = 0;
  virtual void clear_depth() = 0;
  virtual void clear_color_buffer() = 0;
  virtual void clear_color_draw_buffer(uint32 index,
                                       float r,
                                       float g,
                                       float b,
                                       float a) = 0;
  virtual void clear_color_and_depth() = 0;

  virtual void get_viewport(int viewport[4]) = 0;
  // what is set now, for passes that put it back
  virtual bool depth_test_enabled() = 0;
  virtual bool blend_enabled() = 0;
  virtual bool cull_face_enabled() = 0;
  virtual void active_texture(uint32 unit) = 0;
  virtual void bind_texture_2d(TextureHandle texture) = 0;
  // what the shadow maps are made of
  virtual depth_format shadow_depth_format() const
  {
    return { consts::DEPTH_COMPONENT32F, consts::FLOAT };
  }
  virtual void set_line_width(float width) = 0;
  virtual void set_point_size(float size) = 0;
  // what the window shows, width x height from its bottom left: 3 bytes a
  // pixel (blue, green, red), the rows from the bottom up, each padded to a
  // multiple of rowAlignment bytes. False where the backend can't yet.
  virtual bool read_window_pixels(int32 width,
                                  int32 height,
                                  uint32 rowAlignment,
                                  uint8* bgrOut) = 0;
};

}

#endif
