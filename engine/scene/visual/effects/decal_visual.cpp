#include "./decal_visual.h"

#include <engine/rend/rend.h>

namespace scene {
namespace visual {
namespace effects {

decal_visual* decal_visual::m_instance = NULL;

decal_visual*
decal_visual::instance()
{
  if (m_instance == NULL) {
    m_instance = new decal_visual();
  }
  return m_instance;
}

decal_visual::decal_visual()
  : drawable()
  , m_vertex_layout(rend::INVALID_VERTEX_LAYOUT)
{
  m_vertex_buffers[0] = rend::INVALID_BUFFER;
  m_vertex_buffers[1] = rend::INVALID_BUFFER;
}

decal_visual::~decal_visual() {}

void
decal_visual::init()
{
  if (m_state != drawable::STATE_NULL) {
    return;
  }

  static const float positions[] = {
    -1.0f, -1.0f, -1.0f, 1.0f,  -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, -1.0f, 1.0f,  -1.0f,
    -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, 1.0f,  1.0f,  1.0f,  1.0f,  -1.0f, 1.0f,  1.0f,
  };
  static const float uvs[] = {
    0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
  };
  static const uint32 indices[36] = {
    0, 1, 2, 0, 2, 3, 4, 6, 5, 4, 7, 6, 0, 4, 5, 0, 5, 1,
    3, 2, 6, 3, 6, 7, 0, 3, 7, 0, 7, 4, 1, 5, 6, 1, 6, 2,
  };

  rend::context_ifc* ctx = rend::context();
  ASSERT(ctx != NULL);

  m_vertex_layout = ctx->create_vertex_layout();
  ctx->bind_vertex_layout(m_vertex_layout);

  m_vertex_buffers[0] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_VERTEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    sizeof(positions),
    positions);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, m_vertex_buffers[0]);
  ctx->enable_vertex_attrib_array(0);
  ctx->vertex_attrib_pointer(0, 3, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  m_vertex_buffers[1] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_VERTEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    sizeof(uvs),
    uvs);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, m_vertex_buffers[1]);
  ctx->enable_vertex_attrib_array(1);
  ctx->vertex_attrib_pointer(1, 2, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  m_vertex_buffers[2] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_INDEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    sizeof(indices),
    indices);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_INDEX, m_vertex_buffers[2]);

  ctx->bind_vertex_layout(0);
  m_num_attributes = 3;
  drawable::init();
}

void
decal_visual::bind()
{
  if (m_state == drawable::STATE_BOUND) {
    return;
  }
  if (m_state == drawable::STATE_NULL) {
    init();
  }
  ASSERT(m_state == drawable::STATE_READY);
  rend::context()->bind_vertex_layout(m_vertex_layout);
  drawable::bind();
}

void
decal_visual::render(uint32 /*matindex*/)
{
  rend::context_ifc* ctx = rend::context();
  ctx->bind_vertex_layout(m_vertex_layout);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_INDEX, m_vertex_buffers[2]);
  ctx->set_cull_face(true);
  ctx->set_depth_test(false);
  ctx->set_depth_mask(false);
  ctx->draw_elements(
    rend::primitive_type::PRIM_TRIANGLES, 36, rend::index_type::INDEXTYPE_UINT32, 0);
}

void
decal_visual::unbind()
{
  if (m_state == drawable::STATE_READY) {
    return;
  }
  rend::context()->bind_vertex_layout(0);
  drawable::unbind();
}

void
decal_visual::uninit()
{
  if (m_state == drawable::STATE_NULL) {
    return;
  }
  rend::context_ifc* ctx = rend::context();
  if (ctx != NULL) {
    ctx->delete_buffers(3, m_vertex_buffers);
    if (m_vertex_layout != rend::INVALID_VERTEX_LAYOUT) {
      ctx->delete_vertex_layouts(1, &m_vertex_layout);
      m_vertex_layout = rend::INVALID_VERTEX_LAYOUT;
    }
  }
  drawable::uninit();
}

const material_refs_list&
decal_visual::default_material_refs() const
{
  return m_mat_refs;
}

void
decal_visual::add_material_ref(const ::scene::visual::material* mat)
{
  m_mat_refs.push_back(mat->get_reference());
}

} // namespace effects
} // namespace visual
} // namespace scene
