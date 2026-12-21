#ifndef ENGINE_DATA_OBJECTS_OBJECT_H_
#define ENGINE_DATA_OBJECTS_OBJECT_H_

#include "../../ext.h"
#include "../../graphs.h"
#include "../../memory/pointers.h"
#include "../../platf.h"
#include "../../structs/treenode.h"
#include "./../json/jsmnpp.h"
#include "./enums.h"
#include "./object_link.h"

#include "./animatable_targets.h"
#include "./structs.h"

#include "../../geom/collisions/colliders/collres.h"

namespace scene {

class animation;
class scene_node;
class camera_ctl;
class controller;

class light_ctl;
class trigger;
class sound_ctl;
class sound_listener;

class armature_ctl_instance;

namespace visual {
class drawable_instance;

namespace effects {
class decal_spawner;
class trail_renderer;
class particle_emitter;
class gi_probe_grid_ctl;
} // namespace effects

} // namespace visual

} // namespace scene

namespace physics {
class body;
}

namespace geom {

class collider;
class transform;

namespace spline {
class spline_ctl;
class path_follower;
} // namespace spline

namespace nav {
class nav_mesh;
} // namespace nav

} // namespace geom

namespace data {

class og_instance;
class objects_graph;

// typedef structs::pair<_size, game_object_set*>
// g_object_id; // instance id, collection ref
// extern g_object_id NULL_GOID;

class component;
class animator;
class properties_map;

class game_object
  : public data::objects_graph_element
  , public graphs::node
{

  friend class data::object_link;
  friend class data::og_instance;
  friend class data::objects_graph_element;

public:
  friend class ::scene::scene_node; // temporary

  static game_object* get_from_id(const g_object_id& id);

  enum game_obj_type
  {
    OBJTYPE_STATIC = 1, /* skip update is to be triggered ragularly. */
    OBJTYPE_ANIM_STATIC =
      2, /* skip update will be triggered, when changes are applied. For
example, the object has changed frames, and then is updated. */
    OBJTYPE_ANIM_MOVING = 4 /* skip update is not to be called for this type. */
  };

  game_object(const g_object_id& oid = NULL_GOID,
              game_obj_type typ = OBJTYPE_STATIC,
              const structs::string& objname = NULL_STR,
              bool persistent = false);
  game_object(const game_object& oth);
  virtual ~game_object();

  void assign_from(const game_object& oth);

  virtual void clear();

  virtual game_object* copy(const bool inclchild = true,
                            data::objects_graph* to = NULL);

  // component getters

  inline sp<geom::collider>& collider() { return m_collider; }
  inline sp<physics::body>& phys_body() { return m_physics_body; }
  inline sp<::scene::visual::drawable_instance>& drawable_inst()
  {
    return m_drawable_instance;
  }

  inline sp<::scene::scene_node>& scene_node() { return m_scene_node; }
  inline sp<::scene::camera_ctl>& camera_ctl() { return m_camera_ctl; }

  inline sp<geom::spline::spline_ctl>& spline() { return m_spline_ctl; }
  inline sp<geom::spline::path_follower>& path_follower()
  {
    return m_path_follower;
  }
  inline sp<geom::nav::nav_mesh>& nav_mesh()
  {
    return m_nav_mesh;
  }
  inline sp<::scene::controller>& controller() { return m_controller; }

  inline sp<data::og_instance>& og_instance() { return m_og_instance; }

  sp<geom::transform>& transform();

  inline sp<::scene::light_ctl>& light_ctl() { return m_light_ctl; }
  inline sp<::scene::visual::effects::decal_spawner>& decal_spawner()
  {
    return m_decal_spawner;
  }
  inline sp<::scene::trigger>& trigger() { return m_trigger; }
  inline sp<::scene::sound_ctl>& sound_ctl() { return m_sound_ctl; }
  inline sp<::scene::sound_listener>& sound_listener()
  {
    return m_sound_listener;
  }
  inline sp<data::animator>& animator() { return m_animator; }
  inline sp<::scene::visual::effects::trail_renderer>& trail_renderer()
  {
    return m_trail_renderer;
  }
  inline sp<::scene::visual::effects::particle_emitter>& particle_emitter()
  {
    return m_particle_emitter;
  }
  inline sp<::scene::visual::effects::gi_probe_grid_ctl>& gi_probe_grid()
  {
    return m_gi_probe_grid;
  }
  inline sp<data::properties_map>& properties_map() { return m_properties_map; }

  mCLONEABLE(game_object);

  /*void merge(data::game_object& with,
             bool doOverride = false,
             bool recurse = false);*/

  // template<typename J> void set(const sp<J>& entity, const bool regEntity=
  // true);

  // component setters


  void set(const sp<geom::collider>& entity,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<physics::body>& entity,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<::scene::visual::drawable_instance>& entity,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<::scene::scene_node>& snode,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<::scene::camera_ctl>& camctl,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<geom::transform>& transf,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<geom::spline::spline_ctl>& spline_ctl,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<geom::spline::path_follower>& follower,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<geom::nav::nav_mesh>& nav_mesh,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<::scene::controller>& pathnode,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<data::og_instance>& ogInst,
           const bool regent = true,
           const bool skip_node_changed = false);

  void set(const sp<::scene::light_ctl>& lightctl,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<::scene::trigger>& trigg,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<::scene::visual::effects::decal_spawner>& spawn,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<::scene::sound_ctl>& sctl,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<::scene::sound_listener>& slisten,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<data::animator>& anim,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<::scene::visual::effects::trail_renderer>& trail,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<::scene::visual::effects::particle_emitter>& emitter,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<::scene::visual::effects::gi_probe_grid_ctl>& probe_grid,
           const bool regent = true,
           const bool skip_node_changed = false);
  void set(const sp<data::properties_map>& props,
           const bool regent = true,
           const bool skip_node_changed = false);

  void unset(data::component_type comptype, bool hard = false);

  void reg_entity(data::component* entity, const bool regEntity = true);

  void to_json(data::json::object* changes_obj) override;
  void from_json(data::json::object* changes_obj) override;
  void apply_drawinst_json(data::json::object* drawJson);

  void on_collision(const geom::collision_result& collres);

  // nodes hierarchy

  void on_post_elem_added(bool update = true) override;
  void on_post_elem_changed() override;
  void on_pre_elem_removed() override;

  // tree operations
  virtual void init(bool recurse = false);
  virtual void update(const float dt, bool recurse = false);
  virtual void paused_update(bool recurse = false);

  virtual void uninit(bool recurse = false);

public:
  inline const structs::string& name() const { return m_name; }
  void set_name(const structs::string& newname);

  // graph node
  virtual structs::list<graphs::edge*>& graph_edges();

  game_obj_type object_type;

  ::scene::animation* animation;

public:
  void set_delete_on_frame_end(bool dodelete);
  bool is_dead_on_frame_end();

  inline game_object* parent() const { return get_from_id(m_parent_id); }
  inline const g_object_id& parent_id() const { return m_parent_id; }
#ifdef ENV_MODE_DEBUG
  _size pick_scene_id() const;
#endif

  inline const structs::list<game_object*>& child_objects() const
  {
    return m_child_objects;
  }
  inline const structs::hashmap<structs::string, game_object*>& child_map()
    const
  {
    return m_child_objects_map;
  }
  inline const structs::list<structs::string>& child_keys() const
  {
    return m_child_objects_map.keys();
  }

  // update: the object is updated at once (false while objects are put
  // together, before they are whole)
  inline void add_child_node(game_object* nod, bool update = true)
  {
    nod->change_parent(this, update);
  }
  void change_parent(game_object* newparnt, bool update = true);
  void change_parent(const g_object_id& newparnt, bool update = true);
  inline void remove_child_node(game_object* node,
                                game_object* surrogate = NULL)
  {
    remove_child_node(node->name(), surrogate);
  }

  void soft_delete_object(bool recurse = false,
                          game_object* surrogate = NULL,
                          bool silent = false);

  void remove_child_node(const structs::string& key,
                         game_object* surrogate = NULL);
  void clear_children(game_object* surrogate = NULL);

  void add_object_link(data::object_link& link);
  void remove_object_link(data::object_link& link, bool hard = false);

  const structs::list<data::object_link*>& links() const { return m_links; }

  inline void set_is_updated(bool notifyChildren = false,
                             bool notifyParents = false,
                             data::game_object* parentToStopAt = NULL,
                             int notifyDepth = 0);

protected:
  void on_lifestate_set(bool silent) override;

  structs::string m_name;
  g_object_id m_parent_id;

  sp<physics::body> m_physics_body;
  sp<geom::collider> m_collider;
  sp<::scene::visual::drawable_instance> m_drawable_instance;
  sp<::scene::scene_node> m_scene_node;
  sp<geom::transform> m_transform;
  sp<::scene::camera_ctl> m_camera_ctl;
  sp<geom::spline::spline_ctl> m_spline_ctl;
  sp<geom::spline::path_follower> m_path_follower;
  sp<geom::nav::nav_mesh> m_nav_mesh;
  sp<::scene::controller> m_controller;
  sp<data::og_instance> m_og_instance;

  sp<::scene::light_ctl> m_light_ctl;
  sp<::scene::trigger> m_trigger;
  sp<::scene::visual::effects::decal_spawner> m_decal_spawner;
  sp<::scene::sound_ctl> m_sound_ctl;
  sp<::scene::sound_listener> m_sound_listener;
  sp<data::animator> m_animator;
  sp<::scene::visual::effects::trail_renderer> m_trail_renderer;
  sp<::scene::visual::effects::particle_emitter> m_particle_emitter;
  sp<::scene::visual::effects::gi_probe_grid_ctl> m_gi_probe_grid;
  sp<data::properties_map> m_properties_map;

  structs::list<game_object*> m_child_objects;
  structs::hashmap<structs::string, game_object*> m_child_objects_map;

  bool is_true_child_obj(_size chi);
  // forget the name of a child, unless it stands for another one by now
  void unmap_child(game_object* child);

  game_object* closest_root();

  // object links list - This list can contain links that are not alive, but
  // soft deleted
  structs::list<data::object_link*> m_links;
  // runtime cached edges list
  structs::list<graphs::edge*> mc_edges_list;

  void update_link_lists();

  virtual void on_post_link_added(data::object_link& link);
  virtual void on_pre_link_removed(data::object_link& link);

  // cached data
  bool skip_update_call;

public:
  object_query_results_list query_objects(const structs::string& fullName,
                                          _size maxNumItems = 0);

private:
  void query_objects_recursive(const structs::list<structs::string>& queryParts,
                               object_query_results_list& results,
                               int currentIndex,
                               bool dots = false,
                               _size maxNumItems = 0);
};

} // namespace data
#endif