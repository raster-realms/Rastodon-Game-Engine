#ifndef ENGINE_SCENE_LIGHTCTL_H_
#define ENGINE_SCENE_LIGHTCTL_H_

#include "../../input.h"
#include "../../math.h"

#include "../../data/objects.h"
#include "./light.h"

namespace scene {

struct light_shadow_projection_params
{
  float znear;
  float zfar;
  float ortho_half;
};

inline light_shadow_projection_params
compute_light_shadow_projection(::scene::light::light_type type, float lightRange)
{
  light_shadow_projection_params params;
  params.znear = 0.1f;
  params.ortho_half = 0.0f;
  switch (type) {
    case ::scene::light::LIGHT_TYPE_SUN: {
      params.zfar = math::fmin(math::fmax(lightRange, 50.0f), 100.0f);
      params.ortho_half = 15.0f;
    } break;
    default: {
      params.zfar = math::fmax(lightRange, 0.5f);
    } break;
  }
  return params;
}

class light_ctl : public data::component
{
  friend class light;

public:
  light_ctl(::scene::light::light_type type = ::scene::light::LIGHT_TYPE_PROJ_CONE);
  light_ctl(const light_ctl& orig);
  virtual ~light_ctl();

  mCLONEABLE(::scene::light_ctl);

  virtual void init();
  virtual void uninit();
  virtual void update(const float dt);
  virtual void paused_update();

  virtual void reset();

  virtual void to_json(data::json::object* changes_obj);
  virtual void from_json(data::json::object* changes_obj);

  inline ::scene::light* light() const { return m_light; }
  inline gl::texture* shadowmap_tex() const { return m_shadowmap; }
  inline gl::texture* shadowmap_dynamic_tex() const { return m_shadowmap_dynamic; }
  inline ::scene::camera* projector_camera() const { return m_camera; }

  void refresh_runtime();
  void sync_light_for_render();
  bool prepare_light_for_shadow_bake();
  void sync_light_render_state();
  void rebuild_light_type(::scene::light::light_type newType);
  void sync_projector_camera();
  void sync_projector_camera_for_bake();
  void ensure_scene_connected();
  void ensure_dynamic_shadowmap();
  math::vec3 world_light_dir() const;

  bool enabled;
  bool cast_shadows;
  bool use_dynamic_shadow;
  // a sun's static shadows baked once over these world bounds into a map of
  // sun_world_size texels a side (0: none, the cascades hold everything);
  // handed to the light on sync (light::sun_world_*)
  int sun_world_size = 0;
  math::vec3 sun_world_min;
  math::vec3 sun_world_max;
  // the cascades' split distances (light::sun_cascade_split_set; 0: auto)
  float sun_cascade_split_set[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
  // bumped to bake the world map again (the static casters changed)
  int sun_world_revision = 0;
  int m_sun_world_synced_revision = -1;
  ::scene::light::light_type light_type;
  math::vec3 color;
  float intensity;
  float range;
  float spot_angle_deg;
  _size area_id;
  bool active_globally;
  structs::string projection_mask_name;
  math::vec3 aim_target;
  bool use_aim_target;

protected:
  void ensure_light_resources();
  void sync_projector_matrices(bool markShadowDirty);
  void sync_light_properties();
  void register_with_scene();
  void unregister_from_scene();
  void release_owned_resources();

  ::scene::light* m_light;
  ::scene::camera* m_camera;
  gl::texture* m_shadowmap;
  gl::texture* m_shadowmap_dynamic;
  gl::texture* m_projection_mask;
  structs::string m_shadowmap_store_key;
  structs::string m_shadowmap_dynamic_store_key;
  bool m_registered;
  math::vec3 m_last_sync_pos;
  math::quat m_last_sync_rot;
  math::vec3 m_last_sync_aim;
  bool m_has_last_sync;
  math::vec3 m_last_view_cam_pos;
  math::vec3 m_last_view_cam_dir;
  float m_last_view_cam_fov;
  float m_last_view_cam_aspect;
  bool m_has_last_view_cam;
};

class trigger : public data::component
{
public:
  trigger();
  trigger(const trigger& orig);
  virtual ~trigger();

  mCLONEABLE(::scene::trigger);
};

class sound_ctl : public data::component
{
public:
  sound_ctl();
  sound_ctl(const sound_ctl& orig);
  virtual ~sound_ctl();

  mCLONEABLE(::scene::sound_ctl);
};

class sound_listener : public data::component
{
public:
  sound_listener();
  sound_listener(const sound_listener& orig);
  virtual ~sound_listener();

  mCLONEABLE(::scene::sound_listener);
};

}

#endif
