#include <engine/rend/rend.h>

#include "../../../ext.h"
#include "../../../gl.h"
#include "../../../math.h"

#include "../core/drawable.h"

#include "./debugdrawable.h"
#include "./debuginstance.h"

#include "./debugbox.h"
#include "./debugempty.h"
#include "./debugfrustrum.h"
#include "./debugline.h"
#include "./debugpoint.h"
#include "./debugtriangle.h"

namespace scene {
namespace visual {
namespace debug {

int debug_drawable::LINE_WIDTH = 1;
int debug_drawable::LINE_STYLE = 0;
math::vec4 debug_drawable::LINE_COLOR = cCOLOR_WHITE;

debug_drawable*
debug_drawable::get_drawable(const debug_type type)
{
  switch (type) {
    case debug_type::BOX: {
      return debug_box::instance();
    }
    case debug_type::EMPTY: {
      return debug_empty::instance();
    }
    case debug_type::frustrum: {
      return debug_frustrum::instance();
    }
    case debug_type::line: {
      return debug_line::instance();
    }
    case debug_type::POINT: {
      return debug_point::instance();
    }
    case debug_type::triangle: {
      return debug_triangle::instance();
    }
    default: {
      break;
    }
  }
  ASSERT(false);
  return NULL;
}

debug_drawable::debug_drawable()
  : ::scene::visual::drawable()
  , m_drawCount(0)
  , m_posCount(0)
  , m_indexCount(0)
  , debug_numTransforms(0)
  , m_vertexArrayObject(rend::INVALID_VERTEX_LAYOUT)
{
  m_vertexArrayBuffers[0] = rend::INVALID_BUFFER;
  m_vertexArrayBuffers[1] = rend::INVALID_BUFFER;
  m_vertexArrayBuffers[2] = rend::INVALID_BUFFER;
}

debug_drawable::~debug_drawable() {}

void
debug_drawable::init()
{
  if (m_state != drawable::STATE_NULL)
    return;

  rend::context_ifc* ctx = rend::context();
  ASSERT(ctx != NULL);

  const math::vec3* positions_ = positions();
  const float* transfAssoc_ = transformAssoc();
  const uint32* indices_ = indices();

  m_vertexArrayObject = ctx->create_vertex_layout();
  ctx->bind_vertex_layout(m_vertexArrayObject);

  m_vertexArrayBuffers[0] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_VERTEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    m_posCount * sizeof(positions_[0]),
    positions_);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, m_vertexArrayBuffers[0]);
  ctx->enable_vertex_attrib_array(0);
  ctx->vertex_attrib_pointer(0, 3, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  m_vertexArrayBuffers[1] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_VERTEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    m_posCount * sizeof(transfAssoc_[0]),
    transfAssoc_);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, m_vertexArrayBuffers[1]);
  ctx->enable_vertex_attrib_array(1);
  ctx->vertex_attrib_pointer(1, 1, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  m_vertexArrayBuffers[2] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_INDEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    m_indexCount * sizeof(indices_[0]),
    indices_);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_INDEX, m_vertexArrayBuffers[2]);

  ctx->bind_vertex_layout(rend::INVALID_VERTEX_LAYOUT);

  m_num_attributes = 2;
  drawable::init(); // sets the state to ready
}

void
debug_drawable::render(uint32 matindex)
{
  (void)matindex;
  rend::context()->draw_elements(
    rend::primitive_type::PRIM_LINES,
    (int32)m_drawCount,
    rend::index_type::INDEXTYPE_UINT32,
    (void*)0);
}

void
debug_drawable::bind()
{
  ASSERT(m_state == drawable::STATE_READY);

  rend::context()->bind_vertex_layout(m_vertexArrayObject);
  drawable::bind(); // sets the state to bound
}

void
debug_drawable::unbind()
{
  ASSERT(m_state == 2);

  rend::context()->bind_vertex_layout(rend::INVALID_VERTEX_LAYOUT);
  rend::context()->set_line_width(1.0f);
#if !(ENV_PLATF == cENV_WEB)
  rend::context()->set_point_size(1.0f);
#endif

  drawable::unbind(); // sets the state to ready
}

void
debug_drawable::uninit()
{
  if (m_state != 1)
    return;

  rend::context_ifc* ctx = rend::context();
  if (ctx != NULL && m_vertexArrayObject != rend::INVALID_VERTEX_LAYOUT) {
    ctx->delete_buffers(3, m_vertexArrayBuffers);
    m_vertexArrayBuffers[0] = rend::INVALID_BUFFER;
    m_vertexArrayBuffers[1] = rend::INVALID_BUFFER;
    m_vertexArrayBuffers[2] = rend::INVALID_BUFFER;
    rend::VertexLayoutHandle layout = m_vertexArrayObject;
    ctx->delete_vertex_layouts(1, &layout);
    m_vertexArrayObject = rend::INVALID_VERTEX_LAYOUT;
  }

  drawable::uninit(); // sets the state to null
}

const ::scene::visual::material_refs_list&
debug_drawable::default_material_refs() const
{
  return m_mat_refs;
}

void
debug_drawable::add_material_ref(const ::scene::visual::material* mat)
{
  m_mat_refs.push_back(mat->get_reference());
}

}
}
}
