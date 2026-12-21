#ifndef ENGINE_SCENE_LIGHT_H_
#define ENGINE_SCENE_LIGHT_H_

#include "../../dll.h"
#include "../../geom/frustrum.h"
#include "platforms/gles/common/texture.h"
#include "../camera/camera.h"

#include "../visual/meshes/meshinstance.h"
#include "../visual/core/drawable_instance.h"

namespace data {
class game_object;
}

namespace scene {

typedef _size light_id;

// a new stamp for a light's caster lists, unique across lights
unsigned int next_light_caster_stamp();

class light
{
public:
  static ENGINE_DATA ::scene::visual::mesh* light_mesh_box;
  static ENGINE_DATA ::scene::visual::mesh* light_mesh_sphere;

  static void init_meshes();
  static bool are_meshes_ready();

public:
  enum light_type
  {
    LIGHT_TYPE_SUN,
    LIGHT_TYPE_PROJ,
    LIGHT_TYPE_PROJ_CONE,
    LIGHT_TYPE_OMNI,
  };

  light(light_id id,
        light_type lightType,
        ::scene::camera* projectorCamera,
        gl::texture* shadowMap,
        const math::vec3& col = math::vec3(1.0f),
        float power = 1.0f);

  virtual ~light();

  void sync_from_camera();
  void mark_static_shadow_dirty();
  void clear_caster_lists();
  bool has_dynamic_casters() const;

  bool enabled;
  bool cast_shadows;
  bool use_dynamic_shadow;
  bool static_shadow_dirty;
  bool static_shadow_baked;
  bool omni_shadow_baked;

  float range;
  float spot_angle_deg;
  _size visibility_area_id;

  static const int OMNI_FACE_COUNT = 6;
  static const int SUN_CASCADE_COUNT = 4;
  math::mat4 omni_face_projview[OMNI_FACE_COUNT];
  math::mat4 sun_cascade_projview[SUN_CASCADE_COUNT];
  float sun_cascade_splits[SUN_CASCADE_COUNT];
  math::vec3 sun_cascade_min_ls[SUN_CASCADE_COUNT];
  math::vec3 sun_cascade_max_ls[SUN_CASCADE_COUNT];
  math::vec3 sun_cascade_light_right;
  math::vec3 sun_cascade_light_up;
  math::vec3 sun_cascade_light_forward;
  bool sun_cascade_bake_valid;
  math::mat4 static_shadow_projview;

  // the sun's billboard (tree) shadows over fixed world bounds (the game
  // sets them, see bake_sun_world_shadow): baked once into sun_world_map.
  // The camera's cascades are drawn live with every mesh caster.
  bool sun_world_static = false;
  bool sun_world_baked = false;
  int sun_world_size = 0;
  // the game's cascade split distances (m from the camera, the last one the
  // shadows' reach; 0 there: worked out from the shadow distance)
  float sun_cascade_split_set[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
  math::vec3 sun_world_min;
  math::vec3 sun_world_max;
  math::vec3 sun_world_baked_dir;
  math::mat4 sun_world_projview;
  gl::texture* sun_world_map = NULL; // owned

  gl::texture* shadowmap;
  gl::texture* shadowmap_dynamic;
  // whether shadowmap_dynamic was drawn this frame: without moving things near
  // it is not, and has old or no shadows in it
  bool dynamic_shadow_drawn = false;
  gl::texture* projection_mask;

  _size m_baked_static_signature;
  _size m_cached_static_signature;

  void update_static_invalidation();

  ::scene::camera* projector_camera;

  ::scene::visual::mesh_instance* light_volume_mesh;

  math::vec4 light_color_power;

  light_id id;
  light_type kind;

  data::game_object* owner;

  structs::list<data::game_object*> m_interact_static_objects;
  structs::list<data::game_object*> m_interact_anim_static;
  structs::list<data::game_object*> m_interact_anim_moving;
  structs::list<data::game_object*> m_last_shadow_visible;
  unsigned int m_shadow_track_stamp = 0; // marks the objects in m_last_shadow_visible
  unsigned int m_caster_stamp = 0; // marks the objects in the m_interact_ lists
};
}
#endif
