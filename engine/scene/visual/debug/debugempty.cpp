#include <engine/rend/rend.h>

#include "../../../ext.h"
#include "../../../math.h"

#include "./debugdrawable.h"
#include "./debugempty.h"

#include "../../../game/game.h"
#include "../../../settings.h"

namespace scene {
namespace visual {
namespace debug {

debug_empty* debug_empty::m_instance = NULL;
debug_drawable*
debug_empty::instance()
{
  if (debug_empty::m_instance == NULL)
    debug_empty::m_instance = new debug_empty();
  return debug_empty::m_instance;
}

debug_empty::debug_empty()
  : debug_drawable()
{
  m_drawCount = 6;
  m_posCount = 4;
  m_indexCount = 6;

  m_positions[0] = math::vec3(0.0f, 0.0f, 0.0f);
  m_positions[1] = math::vec3(1.0f, 0.0f, 0.0f);
  m_positions[2] = math::vec3(0.0f, 1.0f, 0.0f);
  m_positions[3] = math::vec3(0.0f, 0.0f, 1.0f);

  m_transformAssoc[0] = m_transformAssoc[1] = m_transformAssoc[2] =
    m_transformAssoc[3] = -1.0f;

  m_indices[0] = 0;
  m_indices[2] = m_indices[4] = 0;
  m_indices[1] = 1;
  m_indices[3] = 2;
  m_indices[5] = 3;
}

const math::vec3*
debug_empty::positions() const
{
  return &m_positions[0];
}
const uint32*
debug_empty::indices() const
{
  return &m_indices[0];
}

/*
bool debug_empty::bindInstance(::scene::visual::drawable_instance* objectInstance,
::scene::visual::material* mat)
{
  //TODO: set transform using instance basis
  return debug_drawable::bindInstance(objectInstance, mat);
}
*/

const float*
debug_empty::transformAssoc() const
{
  return &m_transformAssoc[0];
}

void
debug_empty::render(uint32 matindex)
{
  // this caching assumes that the debugs will have a single material
  static gl::shader* matshad_ = NULL;
  static _size line_color_locat_ = cNPOS;
  if (matshad_ == NULL) {

    const ::scene::visual::material_refs_list& matRefs = default_material_refs();
    ASSERT(matRefs.size() > matindex);
    data::material_ref& t = matRefs[matindex];
    ::scene::visual::material* mat_ = t.as_material();

    gl::shader* matshad_ = mat_->get_shader();
    line_color_locat_ = matshad_->get_uniform_locat("line_color");
  }

  rend::context_ifc* ctx = rend::context();
  gl::shader::uniform3f(line_color_locat_, math::vec3(1.0f, 0.0f, 0.0f));
  ctx->draw_elements(
    rend::primitive_type::PRIM_LINES, 2, rend::index_type::INDEXTYPE_UINT32, (void*)0);

  gl::shader::uniform3f(line_color_locat_, math::vec3(0.0f, 1.0f, 0.0f));
  ctx->draw_elements(
    rend::primitive_type::PRIM_LINES, 2, rend::index_type::INDEXTYPE_UINT32, (void*)(2 * sizeof(uint32)));

  gl::shader::uniform3f(line_color_locat_, math::vec3(0.0f, 0.0f, 1.0f));
  ctx->draw_elements(
    rend::primitive_type::PRIM_LINES, 2, rend::index_type::INDEXTYPE_UINT32, (void*)(4 * sizeof(uint32)));
}

}
}
}