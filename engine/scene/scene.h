#ifndef ENGINE_SCENE_SCENE_H_
#define ENGINE_SCENE_SCENE_H_

#include "../dll.h"
#include "../geom.h"
#include "../math.h"
#include "../platf.h"
#include "./camera/camera.h"
#include "./camera/cameractl.h"
#include "./scenenode.h"
#include "./visibility_graph.h"
#include "./visual/core/drawable.h"

#include "./lights/light.h"

// #define MAX_RUNNING_SCENES 4

namespace data {
class bin;
}

namespace physics {
class world;
}

namespace scene {
namespace visual {
namespace effects {
class gi_probe_grid_ctl;
} // namespace effects
} // namespace visual
} // namespace scene

namespace scene {

#ifdef ENV_MODE_DEBUG
extern ENGINE_DATA bool g_gpu_pick_pass_active;
#endif

enum scene_event_type
{
  SCENE_NODE_ADDED_EVENT,
  SCENE_NODE_CHANGED_EVENT,
  SCENE_NODE_DELETED_EVENT,
  SCENE_EVENT_SIZE
};

typedef structs::pair<::scene::visual::drawlist*, _size>
  drawlist_binding; // first= drawlist, second= local material id
typedef structs::pair<::scene::visual::drawable*, _size>
  drawable_binding; // first= drawable, second= ref count

class scene;

class scene_event_hndl
{
public:
  scene_event_hndl(::scene::scene* sceneobj);
  ~scene_event_hndl();

  void on_event(::scene::scene_event_type type, void* args);
  void on_pre_update();
  void on_post_update();
  void on_post_draw();

  ::scene::scene* scene;
};

class scene
  : public platf::display_hndl
  , public data::named_objects_graph
{
public:
  // statics
  static ENGINE_DATA structs::hashmap<structs::string, ::scene::scene*> scenes;
  static ENGINE_DATA ::scene::scene* active_scene;

  enum scene_state
  {
    STATE_NULL,
    STATE_ACTIVE,
    STATE_DEACTIVATED
  };

  scene();
  scene(const structs::string& name);
  virtual ~scene();

  virtual void init();

  virtual void update_scene_collision_trees(const float dt);
  virtual void compute_collisions(const float dt, const float t);
  virtual void pre_update(const float dt, const float t);

  virtual void paused_update();
  virtual void update(const float dt, const float t);

  virtual void post_update(const float dt, const float t);
  virtual void draw(const float dt,
                    const float t,
                    const gl::shader_program::program_type rendertype,
                    gl::uniform_data* extraUniforms = NULL);

  void set_subpixel_jitter(float jitterPxX, float jitterPxY);
  void clear_subpixel_jitter();

  virtual void post_draw(const float dt, const float t);
  virtual void uninit();

  virtual void clear();

  virtual bool raycast(const geom::ray& ray,
                       geom::collider* owncollider,
                       geom::raycast_res& res);
  ::scene::camera* active_camera;
  structs::list<::scene::camera*> cameras;

  structs::list<::scene::light*> lights;

  // rooms that lights belong to (light_ctl::area_id)
  visibility_graph visibility;

  structs::list<::scene::visual::effects::gi_probe_grid_ctl*> gi_probe_grids;

  scene_state state;

  data::bin* binref;

  // per-scene physics world (each scene simulates on its own)
  physics::world* physics_world() const { return m_physics_world; }

  // collisions

  structs::list<geom::collider*> frame_collision_test_queue;

  // const structs::string name;

  // structure
  geom::container_tree dynamic_collider_tree;
  geom::container_tree animated_collider_tree;
  geom::container_tree static_collider_tree;
  geom::container_tree
    virtuals_collider_tree; // This collider tree is for trigger shapes and
                            // ghost-like colliders

  // visuals
  structs::binheap<structs::weighted<drawlist_binding>>
    drawlist_material_bindings;
  structs::list<::scene::visual::drawlist*> drawlists;
  // the bindings as they are drawn: those of a material one after another
  structs::list<drawlist_binding> m_draw_order;
  bool m_draw_order_old = true;
  void sort_draw_order();
  // of those, the ones in view; those of a material the nearest first, so
  // that they hide what is behind them before it is drawn
  structs::list<drawlist_binding> m_seen_order;
  // scratch: those of one material, and how far off each is
  struct seen_binding
  {
    float nearest;
    drawlist_binding bind;
  };
  structs::list<seen_binding> m_seen_run;
  structs::list<seen_binding> m_seen_sort_room;
  void find_seen_order(const ::scene::visual::view_volume& seen);
  // of those, the ones with a caster of the light whose shadows are drawn
  // (see light_culling), listed once for all its views
  structs::list<drawlist_binding> m_shadow_order;
  bool m_shadow_order_used = false;
  void begin_shadow_order();
  void end_shadow_order();

  // display hndl
  virtual void on_window_resize(const int winwidth, const int winheight);

  // scene events
  virtual void on_material_bind(::scene::visual::material* mat,
                                const gl::shader_program::program_type ptype);
  virtual void on_screen_draw(gl::shader* shader);

  inline _size scene_graph_index() const { return 0; }

  // The scene's drawlist of the drawable with these materials (NULL: any), made
  // when there is none yet. The scene owns it.
  ::scene::visual::drawlist* get_drawlist(
    ::scene::visual::drawable* drwbl,
    const _size max_inst_per_buff,
    ::scene::visual::drawlist_ref::requirements* requirements = NULL);
  ::scene::visual::drawlist* find_drawlist(
    ::scene::visual::drawable* drwbl,
    ::scene::visual::drawlist_ref::requirements* requirements = NULL);
  void remove_drawlist(::scene::visual::drawlist* dl);
  // a material's priority has changed: the draw order is sorted again
  inline void priorities_changed() { m_draw_order_old = true; }
  virtual void clear_drawlists();
  virtual void clear_drawlists_for_drawable(::scene::visual::drawable* drwbl);

  // void construct_node(::scene::scene_node* node, bool is_static);
  // Puts the object graph of the file into the scene. Returns the object that
  // holds it, or NULL when the file can't be read.
  data::game_object* spawn_og(const structs::string& ogPath);
  void show_all_drawables_for_editor();
  void connect_object_to_scene(data::game_object* obj);
  virtual void connect_collider(geom::collider* collider);
  virtual void connect_drawable_inst(
    ::scene::visual::drawable_instance* drawableInst);
  virtual void connect_light_ctl(data::game_object* obj);
  virtual void connect_probe_grid_ctl(data::game_object* obj);

  void register_scene_light(::scene::light* lght);
  void unregister_scene_light(::scene::light* lght);

  void register_scene_probe_grid(
    ::scene::visual::effects::gi_probe_grid_ctl* grid);
  void unregister_scene_probe_grid(
    ::scene::visual::effects::gi_probe_grid_ctl* grid);
  ::scene::visual::effects::gi_probe_grid_ctl* find_active_probe_grid() const;

  virtual void on_post_object_added(data::game_object* obj,
                                    bool update = true);
  virtual void on_post_object_changed(data::game_object* obj);
  virtual void on_pre_object_removed(data::game_object* obj);

  structs::list<scene_event_hndl*> __receivers;

protected:
  physics::world* m_physics_world = NULL;

  math::mat4 last_projMatrix;
  math::mat4 last_viewMatrix;
  math::vec2 last_viewportVec;

  bool m_has_subpixel_jitter = false;
  float m_subpixel_jitter_x = 0.0f;
  float m_subpixel_jitter_y = 0.0f;

  structs::list<drawable_binding> drawable_bindings;

  // events
  friend class scene_node;
  virtual void trigger_event(const scene_event_type typ, void* args);

private:
  // Counts the drawlists of a drawable: it is readied for the first one and
  // released with the last one.
  void use_drawable(::scene::visual::drawable* drwbl);
  void release_drawable(::scene::visual::drawable* drwbl);
};

} // namespace scene
#endif