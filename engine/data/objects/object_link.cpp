#include "./object_link.h"

#include "../../structs.h"
#include "./object.h"
#include "./objects_graph.h"
#include "./structs.h"

namespace data {

object_link*
object_link::get_from_id(const g_id& id)
{
  if (id.graph == NULL || id.i == cNPOS) {
    return NULL;
  }
  ASSERT(id.i < id.graph->links().size());
  return id.graph->links()[id.i];
}

object_link::object_link(const data::g_object_id& idA,
                         const data::g_object_id& idB,
                         bool persistent)
  : objects_graph_element(data::g_type::GTYPE_OBJECT_LINK,
                          data::g_id(cNPOS, data::g_type::GTYPE_OBJECT_LINK),
                          persistent)
  , m_id_A(idA)
  , m_id_B(idB)
  , m_obj_A(NULL)
  , m_obj_B(NULL)
  , dir(0)
{}

object_link::object_link(const object_link& oth)
  : objects_graph_element(oth)
  , m_id_A(oth.m_id_A)
  , m_id_B(oth.m_id_B)
  , m_obj_A(NULL)
  , m_obj_B(NULL)
  , link_tag(oth.link_tag)
  , dir(oth.dir)
{}

object_link::~object_link()
{
  remove_refs();
}

void
object_link::remove_refs()
{
  if (m_id_A != NULL_GOID && m_id_B != NULL_GOID) {
    if (m_obj_A == NULL) {
      m_obj_A = data::game_object::get_from_id(m_id_A);
    }
    if (m_obj_B == NULL) {
      m_obj_B = data::game_object::get_from_id(m_id_B);
    }
    ASSERT(m_obj_A->id == m_id_A && m_obj_B->id == m_id_B);

    m_obj_A->remove_object_link(*this, true);
    m_obj_B->remove_object_link(*this, true);
  }
  m_obj_A = NULL;
  m_obj_B = NULL;
}

void
object_link::detach(data::game_object* obj)
{
  data::game_object* other = m_obj_A == obj ? m_obj_B : m_obj_A;
  m_id_A = NULL_GOID;
  m_id_B = NULL_GOID;
  m_obj_A = NULL;
  m_obj_B = NULL;
  if (other != NULL) {
    other->remove_object_link(*this, true);
  }
  obj->remove_object_link(*this, true);
}

void
object_link::to_json(data::json::object* changes_obj)
{
  data::objects_graph_element::to_json(changes_obj);
  (*changes_obj)["link_tag"] = link_tag;
  (*changes_obj)["dir"] = (double)dir;
  data::json::to_json(m_id_A, &(*changes_obj)["A"]);
  data::json::to_json(m_id_B, &(*changes_obj)["B"]);
}

void
object_link::from_json(data::json::object* changes_obj)
{
  data::objects_graph_element::from_json(changes_obj);
  if ((*changes_obj)["link_tag"].type() == data::json::value::TYPE_STRING) {
    link_tag = (*changes_obj)["link_tag"].unwrap<structs::string>();
  }
  if ((*changes_obj)["dir"].type() == data::json::value::TYPE_NUMBER) {
    dir = (int)(*changes_obj)["dir"].unwrap<data::json::number>();
  }
  data::json::parse(&(*changes_obj)["A"], &m_id_A);
  data::json::parse(&(*changes_obj)["B"], &m_id_B);
  update_link_refs(); // (the life state comes before the ids)
}

void
object_link::on_lifestate_set(bool silent)
{
  update_link_refs();
  on_post_elem_changed();
}

// graph edge
const structs::list<graphs::node*>
object_link::neighbours(graphs::node* from) const
{
  structs::list<graphs::node*> neighbours;

  if (is_alive()) {
    ASSERT(m_obj_A != NULL && m_obj_B != NULL);
    graphs::node* nodeA = mSTAT_CAST(graphs::node*, m_obj_A);
    graphs::node* nodeB = mSTAT_CAST(graphs::node*, m_obj_B);
    neighbours.push_back(from == nodeA ? nodeB : nodeA);
  }
  return neighbours;
}

void
object_link::update_link_refs()
{
  // ASSERT(m_id_A != NULL_GOID && m_id_B != NULL_GOID);
  if (m_id_A == NULL_GOID || m_id_B == NULL_GOID) {
    return;
  }

  bool linkAlive = is_alive();
  bool doUnset = !linkAlive;
  bool doSet = false;

  if (m_obj_A == NULL) {
    m_obj_A = data::game_object::get_from_id(m_id_A);
  }
  if (m_obj_B == NULL) {
    m_obj_B = data::game_object::get_from_id(m_id_B);
  }
  ASSERT(m_obj_A->id == m_id_A && m_obj_B->id == m_id_B);
  if (linkAlive) {
    if (m_obj_A->is_alive() && m_obj_B->is_alive()) {
      doSet = true;
    } else {
      doUnset = true;
    }
  }

  if (doSet) {
    m_obj_A->add_object_link(*this);
    m_obj_B->add_object_link(*this);
  } else if (doUnset) {
    m_obj_A->remove_object_link(*this, false);
    m_obj_B->remove_object_link(*this, false);
  }
}

void
object_link::soft_delete_link()
{
  data::objects_graph_element::soft_delete();
}

// tree node virtual methods override
void
object_link::on_post_elem_added(bool update)
{
  if (id.graph != NULL) {
    id.graph->on_post_link_added(this);
  }
}
void
object_link::on_post_elem_changed()
{
  if (id.graph != NULL) {
    id.graph->on_post_link_changed(this);
  }
}
void
object_link::on_pre_elem_removed()
{
  if (id.graph != NULL) {
    id.graph->on_pre_link_removed(this);
  }
}

} // namespace data
