#include "./structs.h"

#include "./enums.h"
#include "./ids_json_impl.h"
#include "./life_state_impl.h"

namespace data {

bool objects_silent_mode_enabled = false;

// ids
g_id NULL_G_ID = g_id(cNPOS, data::g_type::GTYPE_COUNT, NULL);
g_object_id NULL_GOID = g_object_id(cNPOS, NULL);

// objects graph element
objects_graph_element::objects_graph_element(g_type elemtype,
                                             const g_id& id,
                                             bool persistent)
  : gtype(elemtype)
  , id(id)
  , m_life_state(false, persistent)
{}

objects_graph_element::objects_graph_element(const objects_graph_element& oth)
  : gtype(oth.gtype)
  , id(NULL_G_ID)
  , m_life_state(false, oth.m_life_state.is_persistent)
{}

objects_graph_element::~objects_graph_element() {}

void
objects_graph_element::set_alive(bool state)
{
  life_state changed = m_life_state;
  changed.is_alive = state;
  set_lifestate(changed, data::objects_silent_mode_enabled);
}

void
objects_graph_element::set_lifestate(const life_state& state, bool silent)
{
  if (state != m_life_state) {
    m_life_state = state;
    on_lifestate_set(silent);
  }
}

void
objects_graph_element::to_json(data::json::object* changes_obj)
{
  data::json::to_json(m_life_state, &(*changes_obj)["life_state"]);
}

void
objects_graph_element::from_json(data::json::object* changes_obj)
{
  data::json::value& val = (*changes_obj)["life_state"];
  if (val.type() != data::json::value::TYPE_NIL) {
    data::json::parse(&val, &m_life_state);
    on_lifestate_set(true);
  }
}

void
objects_graph_element::soft_delete()
{
  set_alive(false);
}

object_query_result NULL_OBJQUERY= object_query_result();

} // namespace data