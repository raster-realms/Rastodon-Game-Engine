#include "./material.h"
#include "../../../data/memstore/memstore.h"
#include "../../../data/memstore/memstore_resource.h"
#include "../../../gl.h"

namespace scene {
namespace visual {

material::material(const structs::string& matname, gl::shader* shad)
  : data::memstore_resource(matname, data::res_type::RESTYPE_MATERIAL)
  , m_shader(NULL)
  , is_translucent(false)
  , shadow_bind_textures(false)
  , priority(0.0f)
{
  set_shader(shad);
}

material::~material() {}

void
material::bind()
{
  report_usage();
  if (m_shader != NULL && storeref != NULL) {
    storeref->note_shader_bind(m_shader);
  }
}

}
}