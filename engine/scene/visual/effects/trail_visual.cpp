#include "./trail_visual.h"

#include <engine/rend/rend.h>

namespace scene {
namespace visual {
namespace effects {

uint32 trail_visual::npnts = TRAIL_NPNTS;
uint32 trail_visual::nverts = TRAIL_NPNTS * 2 + 1;
trail_visual* trail_visual::m_instance = NULL;

trail_visual*
trail_visual::instance()
{
  if (m_instance == NULL) {
    m_instance = new trail_visual();
  }
  return m_instance;
}

trail_visual::trail_visual()
  : drawable()
  , m_vertex_layout(rend::INVALID_VERTEX_LAYOUT)
{
  for (int vi = 0; vi < (int)trail_visual::npnts; vi++) {
    bcs_[vi * 2] = -1.0f;
    bcs_[vi * 2 + 1] = 1.0f;
    transf_assoc_[vi * 2] = (float)vi;
    transf_assoc_[vi * 2 + 1] = (float)vi;
    tex_offs_[vi * 2] = tex_offs_[vi * 2 + 1] = (float)vi;
  }
  bcs_[trail_visual::nverts - 1] = -1.0f;
  transf_assoc_[trail_visual::nverts - 1] =
    transf_assoc_[trail_visual::nverts - 2];
  tex_offs_[trail_visual::nverts - 1] = 1.0f;

  for (int i = 0; i < VBO_SIZE; i++) {
    m_vertex_buffers[i] = rend::INVALID_BUFFER;
  }
}

trail_visual::~trail_visual() {}

void
trail_visual::init()
{
  if (m_state != drawable::STATE_NULL) {
    return;
  }

  const uint32 nverts_ = trail_visual::nverts;
  rend::context_ifc* ctx = rend::context();
  ASSERT(ctx != NULL);

  m_vertex_layout = ctx->create_vertex_layout();
  ctx->bind_vertex_layout(m_vertex_layout);

  m_vertex_buffers[VBO_CENTRIC] = ctx->create_buffer(rend::buffer_target::BUFTARGET_VERTEX,
                                                     rend::buffer_usage::BUFUSAGE_STATIC,
                                                     nverts_ * sizeof(bcs_[0]),
                                                     bcs_);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, m_vertex_buffers[VBO_CENTRIC]);
  ctx->enable_vertex_attrib_array(0);
  ctx->vertex_attrib_pointer(0, 1, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  m_vertex_buffers[VBO_TASS] =
    ctx->create_buffer(rend::buffer_target::BUFTARGET_VERTEX,
                       rend::buffer_usage::BUFUSAGE_STATIC,
                       nverts_ * sizeof(transf_assoc_[0]),
                       transf_assoc_);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, m_vertex_buffers[VBO_TASS]);
  ctx->enable_vertex_attrib_array(1);
  ctx->vertex_attrib_pointer(1, 1, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  m_vertex_buffers[VBO_TOFF] =
    ctx->create_buffer(rend::buffer_target::BUFTARGET_VERTEX,
                       rend::buffer_usage::BUFUSAGE_STATIC,
                       nverts_ * sizeof(tex_offs_[0]),
                       tex_offs_);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, m_vertex_buffers[VBO_TOFF]);
  ctx->enable_vertex_attrib_array(2);
  ctx->vertex_attrib_pointer(2, 1, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  ctx->bind_vertex_layout(0);
  m_num_attributes = VBO_SIZE;
  drawable::init();
}

void
trail_visual::bind()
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
trail_visual::render(uint32 /*matindex*/)
{
  rend::context_ifc* ctx = rend::context();
  ctx->set_cull_face(false);
  ctx->draw_arrays(
    rend::primitive_type::PRIM_TRIANGLE_STRIP, 0, (int32)trail_visual::nverts);
  ctx->set_cull_face(true);
}

void
trail_visual::unbind()
{
  if (m_state == drawable::STATE_READY) {
    return;
  }
  rend::context()->bind_vertex_layout(0);
  drawable::unbind();
}

void
trail_visual::uninit()
{
  if (m_state == drawable::STATE_NULL) {
    return;
  }
  rend::context_ifc* ctx = rend::context();
  if (ctx != NULL) {
    ctx->delete_buffers(VBO_SIZE, m_vertex_buffers);
    if (m_vertex_layout != rend::INVALID_VERTEX_LAYOUT) {
      ctx->delete_vertex_layouts(1, &m_vertex_layout);
      m_vertex_layout = rend::INVALID_VERTEX_LAYOUT;
    }
  }
  drawable::uninit();
}

const material_refs_list&
trail_visual::default_material_refs() const
{
  return m_mat_refs;
}

void
trail_visual::add_material_ref(const ::scene::visual::material* mat)
{
  m_mat_refs.push_back(mat->get_reference());
}

} // namespace effects
} // namespace visual
} // namespace scene
