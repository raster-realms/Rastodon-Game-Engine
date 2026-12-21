#include "./objects_graph.h"

#include "../../game/game.h"
#include "../../geom.h"
#include "../../geom/collisions/aabbtree.h"
#include "../../geom/spline/path_follower.h"
#include "../../geom/transform.h"
#include "../../physics.h"
#include "../../scene.h"
#include "./../json/jsmnpp.h"
#include "./og/og_instance.h"

namespace data {

structs::hashmap<structs::string, objects_graph*> objects_graph::global_graphs =
  structs::hashmap<structs::string, objects_graph*>();

structs::string
objects_graph::element_to_string(data::objects_graph_element* elem)
{
  if (elem->gtype == data::g_type::GTYPE_OBJECT) {
    data::game_object* obj = mSTAT_CAST(data::game_object*, elem);
    structs::string queryString = obj->name();
    if (queryString.getLength() > 0) {
      return queryString;
    }
    char idStr[256] = { '\0' };
    platf::snprintf(idStr,
                     256,
                     "obj #%d (%s)",
                     (*obj).id.i,
                     (*obj).id.graph->get_id().cstr());
    return idStr;
  } else {
    ASSERT(false);
    return "";
  }
}

// game object collection
objects_graph::objects_graph(game_object* rootgameobj)
  : m_objects(&m_objects_allocator)
  , m_root_object(rootgameobj)
{
  if (m_root_object != NULL) {
    PROPERTIES_DO_SILENT({ add_game_object(m_root_object); })
  }
}

objects_graph::~objects_graph()
{
  // the links first: they tell the objects at their ends
  clear_object_links();
  clear_game_objects();
  // mSAFE_DELETE(m_root_object);
}

void
objects_graph::copy_instance_links_from(const objects_graph* source,
                                        int sourceToInstanceOffset)
{
  if (source == NULL) {
    return;
  }

  const structs::list<data::object_link*>& sourceLinks = source->links();
  for (int li = 0; li < sourceLinks.size(); ++li) {
    data::object_link* srcLink = sourceLinks[li];
    if (srcLink == NULL || !srcLink->is_alive()) {
      continue;
    }

    const data::g_object_id idA = srcLink->m_id_A;
    const data::g_object_id idB = srcLink->m_id_B;
    const int instanceIndexA = (int)idA.i + sourceToInstanceOffset;
    const int instanceIndexB = (int)idB.i + sourceToInstanceOffset;
    if (idA.i == cNPOS || idB.i == cNPOS || instanceIndexA < 0 ||
        instanceIndexB < 0 || instanceIndexA >= (_size)m_objects.size() ||
        instanceIndexB >= (_size)m_objects.size()) {
      continue;
    }

    data::game_object* objA = m_objects[instanceIndexA];
    data::game_object* objB = m_objects[instanceIndexB];
    if (objA == NULL || objB == NULL) {
      continue;
    }

    data::object_link* clonedLink = srcLink->clone();
    clonedLink->m_id_A = objA->id;
    clonedLink->m_id_B = objB->id;
    add_object_link(clonedLink);
    clonedLink->set_lifestate(srcLink->lifestate(), true);
    clonedLink->update_link_refs();
  }
}

void
objects_graph::move_followers(float dt)
{
  if (geom::spline::path_follower::count() == 0) {
    return;
  }
  for (int i = 0; i < m_objects.size(); ++i) {
    data::game_object* obj = m_objects[i];
    // (the host of an og instance is in its list, but of another graph)
    if (obj == NULL || obj->id.graph != this || !obj->is_alive()) {
      continue;
    }
    if (obj->path_follower().ref() != NULL) {
      obj->path_follower()->move(dt);
    }
    if (obj->og_instance().ref() != NULL) {
      obj->og_instance()->move_followers(dt);
    }
  }
}

void
objects_graph::on_post_object_added(game_object* obj)
{
  if (obj->id.graph != this) {
    return;
  }
  obj->transform()->m_is_updated = true;
  obj->init(true);

  if (!properties_silent_mode_enabled) {
    obj->update(0.0, true);
  }
}
void
objects_graph::on_post_object_changed(game_object* obj)
{}
void
objects_graph::on_pre_object_removed(game_object* obj)
{}

void
objects_graph::on_post_link_added(object_link* link)
{}
void
objects_graph::on_post_link_changed(object_link* link)
{}
void
objects_graph::on_pre_link_removed(object_link* link)
{}

const structs::hashmap<structs::string, data::game_object*>&
objects_graph::objects_map() const
{
  return m_root_object->child_map();
}

static void
add_obj_to_names_map(structs::hashmap<structs::string, data::game_object*>& map,
                     data::game_object* obj)
{
  if (obj == NULL) {
    return;
  }
  map.set(objects_graph::element_to_string(obj), obj);
  for (int chi = 0; chi < obj->child_objects().size(); chi++) {
    data::game_object* chiObj = obj->child_objects()[chi];
    if (chiObj != NULL) {
      add_obj_to_names_map(map, chiObj);
    }
  }
}


object_query_results_list objects_graph::query_objects(const structs::string& queryStr) {
  return root_object()->query_objects(queryStr);
}

object_query_result objects_graph::query_object(const structs::string& queryStr) {
  object_query_results_list objsQueryRes= root_object()->query_objects(queryStr, 1 /* Search for only 1 result. */);
  ASSERT(objsQueryRes.size() <= 1);//There must be one unique result.
  if(objsQueryRes.size() > 0){
    objsQueryRes[0].is_successful= objsQueryRes.size() == 1;
    return objsQueryRes[0];
  }
  return NULL_OBJQUERY;
}

// named game object set
named_objects_graph::named_objects_graph(game_object* rootgameobj,
                                         const structs::string& collname)
  : objects_graph(rootgameobj)
  , name(collname)

{
  ASSERT(m_root_object != NULL);
  global_graphs.set(get_id(), this);
}

named_objects_graph::~named_objects_graph()
{
  global_graphs.remove(get_id());
}

structs::string
named_objects_graph::get_id()
{
  return name;
}

} // namespace data