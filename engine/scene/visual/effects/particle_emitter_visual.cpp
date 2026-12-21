#include "./particle_emitter_visual.h"

#include <engine/rend/rend.h>

namespace scene {
namespace visual {
namespace effects {

particle_emitter_visual* particle_emitter_visual::m_instance = NULL;

particle_emitter_visual*
particle_emitter_visual::instance()
{
  if (m_instance == NULL) {
    m_instance = new particle_emitter_visual();
  }
  return m_instance;
}

particle_emitter_visual::particle_emitter_visual()
  : drawable()
  , curr_num_part(0)
  , m_vertex_layout(rend::INVALID_VERTEX_LAYOUT)
{
  m_vertex_buffers[0] = rend::INVALID_BUFFER;
  m_vertex_buffers[1] = rend::INVALID_BUFFER;
}

particle_emitter_visual::~particle_emitter_visual() {}

void
particle_emitter_visual::init()
{
  if (m_state != drawable::STATE_NULL) {
    return;
  }

  static const math::vec3 vertices[] = {
    math::vec3(-1.0f, -1.0f, 0.0f),
    math::vec3(1.0f, -1.0f, 0.0f),
    math::vec3(-1.0f, 1.0f, 0.0f),
    math::vec3(1.0f, 1.0f, 0.0f),
  };
  static const uint32 indices[6] = { 0, 1, 3, 0, 3, 2 };

  rend::context_ifc* ctx = rend::context();
  ASSERT(ctx != NULL);

  m_vertex_layout = ctx->create_vertex_layout();
  ctx->bind_vertex_layout(m_vertex_layout);

  m_vertex_buffers[0] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_VERTEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    sizeof(vertices),
    vertices);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, m_vertex_buffers[0]);
  ctx->enable_vertex_attrib_array(0);
  ctx->vertex_attrib_pointer(
    0, 3, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  m_vertex_buffers[1] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_INDEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    sizeof(indices),
    indices);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_INDEX, m_vertex_buffers[1]);

  ctx->bind_vertex_layout(0);
  m_num_attributes = 1;
  drawable::init();
}

void
particle_emitter_visual::bind()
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
particle_emitter_visual::render(uint32 matindex)
{
  render_instanced(matindex, curr_num_part);
}

void
particle_emitter_visual::render_instanced(uint32 /*matindex*/,
                                          _size /*num_instances*/)
{
  if (curr_num_part == 0) {
    return;
  }
  rend::context_ifc* ctx = rend::context();
  ctx->bind_vertex_layout(m_vertex_layout);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_INDEX, m_vertex_buffers[1]);
  ctx->set_cull_face(false);
  ctx->set_depth_test(true);
  ctx->set_depth_func(rend::depth_func::DEPTHFUNC_LEQUAL);
  ctx->set_depth_mask(true);
  ctx->draw_elements_instanced(
    rend::primitive_type::PRIM_TRIANGLES,
    6,
    rend::index_type::INDEXTYPE_UINT32,
    (void*)(0 * sizeof(uint32)),
    (int32)curr_num_part);
  ctx->set_cull_face(true);
}

void
particle_emitter_visual::unbind()
{
  if (m_state == drawable::STATE_READY) {
    return;
  }
  rend::context()->bind_vertex_layout(0);
  drawable::unbind();
}

void
particle_emitter_visual::uninit()
{
  if (m_state == drawable::STATE_NULL) {
    return;
  }
  rend::context_ifc* ctx = rend::context();
  if (ctx != NULL) {
    ctx->delete_buffers(2, m_vertex_buffers);
    if (m_vertex_layout != rend::INVALID_VERTEX_LAYOUT) {
      ctx->delete_vertex_layouts(1, &m_vertex_layout);
      m_vertex_layout = rend::INVALID_VERTEX_LAYOUT;
    }
  }
  drawable::uninit();
}

const material_refs_list&
particle_emitter_visual::default_material_refs() const
{
  return m_mat_refs;
}

void
particle_emitter_visual::add_material_ref(const ::scene::visual::material* mat)
{
  m_mat_refs.push_back(mat->get_reference());
}

} // namespace effects
} // namespace visual
} // namespace scene
