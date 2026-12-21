#include "./drawable.h"

#include "../../../game/game.h"
#include "../../../settings.h"
#include "../../scene.h"

namespace scene {
namespace visual {

_size drawable::id_counter = 0;

drawable::drawable()
    : m_state(state::STATE_NULL)
      //, name(drwblname)
      ,
      id(id_counter++),
      m_num_attributes(0),
      priority(0) {}

drawable::~drawable() {}

void drawable::init() { m_state = drawable::state::STATE_READY; }
void drawable::uninit()
{
  m_state = drawable::state::STATE_NULL;
  m_instance_layout = 0; // (its vertex layout is gone)
}

void drawable::bind() { m_state = drawable::state::STATE_BOUND; }
void drawable::unbind() { m_state = drawable::state::STATE_READY; }

void drawable::render(uint32 matindex) { ASSERT(false); }
void drawable::render_instanced(uint32 matindex, _size num_instances) {
  ASSERT(false);
}

drawable_type drawable::get_drawable_type() const {
  return drawable_type::DRAWTYPE_GENERIC;
}
// materials
/*void drawable::add_material_ref(const ::scene::visual::material* mat)
{
  ASSERT(mat != NULL);
  uint32 locali = m_mat_ids.size();
  m_mat_ids.push_back(material_binding(locali, mat->get_reference()));
}

void drawable::add_material_ref(const data::resource_ref& gmatref)
{
  ::scene::visual::material* mat_=
gmatref.get_resource<::scene::visual::material>(); add_material_ref(mat_);
}*/

/*_size drawable::get_locamat_id(const data::resource_ref& gmatref) const
{
  for(int mi= 0; mi< m_mat_ids.size(); mi++)
  {
    if(m_mat_ids[mi].second == gmatref) { return m_mat_ids[mi].first; }
  }
  return cNPOS;
}*/

}  // namespace visual
}  // namespace scene