#ifndef ENGINE_DATA_OBJECTS_STRUCTS_H_
#define ENGINE_DATA_OBJECTS_STRUCTS_H_

#include "../../dll.h"
#include "../../structs.h"
#include "../json/jsmnpp.h"
#include "./enums.h"

namespace scene{
  class armature_ctl;
  class armature_ctl_instance;
}

namespace data {

// While it is on, objects and links are put together without reacting yet: an
// object added to a graph is not updated at once, and set_alive does not tell
// the og or the graph.
extern ENGINE_DATA bool objects_silent_mode_enabled;

#define OBJECTS_DO_SILENT(code)                                                \
  {                                                                            \
    const bool old_objects_silent_state = data::objects_silent_mode_enabled;   \
    data::objects_silent_mode_enabled = true;                                  \
    { code } data::objects_silent_mode_enabled = old_objects_silent_state;     \
  }

class game_object;
// class game_object_set;
class objects_graph;

// ids

class g_id
{
public:
  g_id(_size id = cNPOS,
       g_type gtype = g_type::GTYPE_COUNT,
       objects_graph* graph = NULL)
    : i(id)
    , gtype(gtype)
    , graph(graph)
  {}

  inline bool operator==(const g_id& oth) const
  {
    return i == oth.i && gtype == oth.gtype && graph == oth.graph;
  }
  inline bool operator!=(const g_id& oth) const { return !((*this) == oth); }

  _size i;
  g_type gtype;
  objects_graph* graph;
};

class g_object_id : public g_id
{
public:
  g_object_id(_size id = cNPOS, objects_graph* graph = NULL)
    : g_id(id, g_type::GTYPE_OBJECT, graph)
  {}
  g_object_id(const g_id& oth)
    : g_id(oth.i, g_type::GTYPE_OBJECT, oth.graph)
  {
    ASSERT(oth.gtype == g_type::GTYPE_OBJECT);
  }
  inline g_id as_gid() const
  {
    ASSERT(gtype == data::g_type::GTYPE_OBJECT);
    return g_id(i, data::g_type::GTYPE_OBJECT, graph);
  }
};

extern ENGINE_DATA g_id NULL_G_ID;
extern ENGINE_DATA g_object_id NULL_GOID;

class objects_graph_element;

// life state
class life_state
{
public:
  inline life_state(bool alive = false, bool pers = false)
    : is_alive(alive)
    , is_newly_created(false)
    , is_persistent(pers)
  {}
  inline life_state(const life_state& oth)
    : is_alive(oth.is_alive)
    , is_newly_created(oth.is_newly_created)
    , is_persistent(oth.is_persistent)
  {}
  bool is_alive, is_newly_created, is_persistent;

  inline bool operator==(const life_state& oth) const
  {
    return !(*this != oth);
  }
  inline bool operator!=(const life_state& oth) const
  {
    return (is_alive != oth.is_alive ||
            is_newly_created != oth.is_newly_created ||
            is_persistent != oth.is_persistent);
  }
};

// What a game object and a link between two of them have in common.
class objects_graph_element
{
public:
  objects_graph_element(data::g_type elemtype,
                        const g_id& id = NULL_G_ID,
                        bool persistent = false);
  // (the copy is in no graph, and not alive)
  objects_graph_element(const objects_graph_element& oth);

  virtual ~objects_graph_element();

  virtual void to_json(data::json::object* changes_obj);
  virtual void from_json(data::json::object* changes_obj);

  virtual void soft_delete();

  inline bool is_alive() const { return m_life_state.is_alive; }
  void set_alive(bool state);

  inline const life_state& lifestate() const { return m_life_state; }
  void set_lifestate(const life_state& state, bool silent);

  g_type gtype;
  g_id id;

  virtual void on_post_elem_added() = 0;
  virtual void on_post_elem_changed() = 0;
  virtual void on_pre_elem_removed() = 0;

protected:
  // after the life state is set
  virtual void on_lifestate_set(bool silent) = 0;

  life_state m_life_state;
};

struct object_query_result {

  object_query_result(g_object_id oid= NULL_GOID):
    object_id(oid), object_ptr(NULL), armature_ptr(NULL), armature_instance_ptr(NULL), armature_joint_index(cNPOS32), query_type(object_query_type::OBJQUERY_OBJONLY), is_successful(false) {}

  object_query_result(const object_query_result& oth):
    object_id(oth.object_id), object_ptr(oth.object_ptr), armature_ptr(oth.armature_ptr), armature_instance_ptr(oth.armature_instance_ptr), armature_joint_index(oth.armature_joint_index), query_type(oth.query_type), is_successful(oth.is_successful) {}

  inline bool has_animatable_armature() const {
    return is_successful && armature_instance_ptr != NULL &&
           (query_type == object_query_type::OBJQUERY_ARMATURE ||
            query_type == object_query_type::OBJQUERY_ARMATURE_JOINT);
  }

  operator bool() const {
      return is_successful;
  }

  g_object_id object_id;
  game_object* object_ptr;
  ::scene::armature_ctl* armature_ptr;
  ::scene::armature_ctl_instance* armature_instance_ptr;
  uint32 armature_joint_index;
  object_query_type query_type;
  bool is_successful;
};

typedef structs::list<object_query_result> object_query_results_list; 

extern ENGINE_DATA object_query_result NULL_OBJQUERY;

} // namespace data
#endif