#ifndef ENGINE_DATA_OBJECTS_GRAPH_H_
#define ENGINE_DATA_OBJECTS_GRAPH_H_

#include "../../dll.h"
#include "./enums.h"
#include "./object.h"
#include "./object_link.h"
#include "./structs.h"

namespace data {

class objects_graph
{
public:
  static ENGINE_DATA structs::hashmap<structs::string, objects_graph*> global_graphs;

  static structs::string element_to_string(data::objects_graph_element* elem);

  objects_graph(game_object* rootgameobj = NULL);
  virtual ~objects_graph();

  // ids

  // graph id
  virtual structs::string get_id() = 0;

  inline g_id next_gid(const data::g_type gtype)
  {
    switch (gtype) {
      case data::g_type::GTYPE_OBJECT:
        return g_id(m_objects.size(), gtype, this);
      case data::g_type::GTYPE_OBJECT_LINK:
        return g_id(m_links.size(), gtype, this);
      default:
        ASSERT(false);
        return NULL_G_ID;
    }
  }

  inline g_object_id next_g_object_id()
  {
    return g_object_id(m_objects.size(), this);
  }

  data::game_object* get_object_by_id(const data::g_object_id& id) const {
    ASSERT(id.graph == this && id.gtype == data::g_type::GTYPE_OBJECT);
    if (id.graph != this || id.gtype != data::g_type::GTYPE_OBJECT) {
      return NULL;
    }
    if (id.i >= m_objects.size()) {
      return NULL;
    }
    return m_objects[id.i];
  }

  // game objects

  // silent: as for set_alive
  inline void add_game_object(game_object* obj, bool silent = false)
  {
    ASSERT(obj != NULL);
    if (obj == NULL) {
      return;
    }
    if (obj->id == data::NULL_GOID ||
        (obj->id.i == cNPOS && obj->id.graph == this)) {
      obj->id = next_g_object_id();
    }
    m_objects.push_back(obj);
    obj->set_alive(true, silent);
  }
  inline void remove_game_object(game_object* obj, bool softDelete = true)
  {
    ASSERT(obj != NULL);
    if (obj == NULL) {
      return;
    }
    ASSERT(obj->id.graph == this);
    if (obj->id.graph != this) {
      return;
    }
    // soft delete and remove
    if (softDelete) {
      obj->soft_delete_object();
    }
    m_objects[obj->id.i] = NULL;
  }

  inline void clear_game_objects()
  {
    // soft delete
    for (int di = 0; di < m_objects.size(); di++) {
      data::game_object* hh_ = m_objects[di];
      if (hh_ == NULL) {
        continue;
      }
      if (hh_->id.graph != this) {
        // the host of an og instance: its children still have to find it, to
        // leave its list
        continue;
      }
      hh_->change_parent((data::game_object*)NULL, false);
      if (hh_->is_alive()) {
        hh_->soft_delete_object(false, NULL, true);
      }
    }
    // hard delete for real
    for (int di = 0; di < m_objects.size(); di++) {
      data::game_object* hh_ = m_objects[di];
      if (hh_ == NULL) {
        continue;
      }
      if (hh_->id.graph == this) {
        mSAFE_DELETE(hh_); // hard delete on clear
      }
      m_objects[di] = NULL;
    }
    m_objects.clear();
    m_root_object = NULL;
  }

  // Moves the path followers, also those inside of og instances.
  void move_followers(float dt);

  // update: the object is updated at once
  virtual void on_post_object_added(game_object* obj, bool update = true);
  virtual void on_post_object_changed(game_object* obj);
  virtual void on_pre_object_removed(game_object* obj);

  virtual void on_post_link_added(object_link* link);
  virtual void on_post_link_changed(object_link* link);
  virtual void on_pre_link_removed(object_link* link);

  void set_root_object_ref(data::game_object* gameObj)
  {
    m_root_object = gameObj;
  }

  virtual structs::string generate_new_object_name(
    const structs::string& postfix)
  {
    // TODO: Change with structs::string reserve here and elsewhere
    static char nam_[256] = { '\0' };
    platf::snprintf(nam_, 256, "%d", objects().size());
    structs::string newname = structs::string(nam_);
    if (objects_map().keys().find(newname) != objects_map().keys().end()) {
      structs::string actResult = structs::string("_");
      return actResult + newname;
    }
    _size underscIndex = platf::str_find("_", postfix.cstr());
    if (underscIndex != cNPOS) {
      structs::string actualPostFix =
        structs::string(postfix.cstr(), underscIndex, postfix.getLength());
      return newname + actualPostFix;
    }
    return newname;
  }

  inline void process_deletion_queue()
  {
    for (int di = 0; di < delete_obj_queue.size(); di++) {
      data::game_object* hh_ = delete_obj_queue[di];
      if (hh_ == NULL) {
        continue;
      }
      hh_->soft_delete_object();
    }
    delete_obj_queue.clear();
  }

  inline game_object* root_object()
  {
    if (m_root_object == NULL) {
      m_root_object = new game_object();
    }
    // m_root_object->set_alive(true);
    return m_root_object;
  }
  inline const structs::list<data::game_object*>& objects() const
  {
    return m_objects;
  }
  inline const structs::list<data::object_link*>& links() const
  {
    return m_links;
  }

  virtual const structs::hashmap<structs::string, data::game_object*>&
  objects_map() const;


  // object links

  inline void add_object_link(data::object_link* link)
  {
    ASSERT(link != NULL);
    if (link == NULL) {
      return;
    }
    // Object ids can be null, in a special case when the link is loaded from a
    // chunk file.
    ASSERT(
      (link->m_id_A.graph == this && link->m_id_B.graph == this) ||
      (link->m_id_A == data::NULL_GOID && link->m_id_B == data::NULL_GOID));
    if (link->m_id_A.graph != this && link->m_id_B.graph != this) {
      return;
    }
    link->id = next_gid(data::g_type::GTYPE_OBJECT_LINK);
    m_links.push_back(link);
  }
  // silent: as for set_alive
  inline void remove_object_link(data::object_link* link, bool silent = false)
  {
    ASSERT(link != NULL);
    if (link == NULL) {
      return;
    }
    ASSERT(link->id.graph == this);
    if (link->id.graph != this) {
      return;
    }
    link->soft_delete(silent);
    structs::list<data::object_link*>::itt linkItt = m_links.find(link);
    if (linkItt != m_links.end()) {
      m_links.remove(linkItt);
    }
  }

  inline void clear_object_links()
  {
    // soft delete
    for (int i = 0; i < m_links.size(); i++) {
      data::object_link* link = m_links[i];
      if (link == NULL) {
        continue;
      }
      if (link->is_alive()) {
        link->soft_delete(true); // (deleted right after)
      }
      if (link->id.graph == this) {
        mSAFE_DELETE(link); // hard delete on clear
      }
      m_links[i] = NULL;
    }
    m_links.clear();
  }

  void copy_instance_links_from(const objects_graph* source,
                                int sourceToInstanceOffset = 0);

  object_query_results_list query_objects(const structs::string& queryStr);
  object_query_result query_object(const structs::string& queryStr);

public:
  structs::list<data::game_object*> delete_obj_queue;

protected:
  // game objects
  structs::list<data::game_object*> m_objects;

  memory::heap_allocator m_objects_allocator;
  data::game_object* m_root_object;

  // object links
  structs::list<data::object_link*> m_links;
};

// named objects graph
class named_objects_graph : public objects_graph
{
public:
  named_objects_graph(game_object* rootgameobj,
                      const structs::string& collname);

  virtual ~named_objects_graph();

  virtual structs::string get_id();

  structs::string name;
};

} // namespace data
#endif