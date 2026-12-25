#ifndef ENGINE_SCENE_LIGHT_CULLING_H_
#define ENGINE_SCENE_LIGHT_CULLING_H_

#include "./light.h"

#include "../../geom/frustrum.h"

namespace data {
class game_object;
}

namespace scene {

class scene;

enum shadow_pass_type
{
  SHADOW_PASS_STATIC = 0,
  SHADOW_PASS_DYNAMIC = 1,
  SHADOW_PASS_ALL = 2,
};

// The part of space from where a shadow can fall into what is seen: planes along
// the light, their normals outwards. A caster wholly outside one of them is left
// out of a shadow map (none: all are drawn).
struct shadow_reach
{
  static const int PLANES_MAX = 8;
  int count = 0;
  math::vec4 planes[PLANES_MAX];
};

void cull_light_casters(scene* scene, light* lght);
void cull_colliderless_light_casters(scene* scene, light* lght);
void refresh_light_caster_armatures(light* lght);
void refresh_light_caster_armatures(light* lght, shadow_pass_type passType);
void clear_light_shadow_visibility(light* lght);
// every static caster inside the frustum listed and shown (the sun's world
// shadow bake)
void gather_static_casters_in_frustum(scene* scene, light* lght, geom::frustrum& frustum);
// while on, the billboard pool draws into the shadow pass, turned to face
// the sun and cut out by its alpha (the sun's world shadow bake)
void begin_sun_billboard_bake(const math::vec3& sunDirection);
void end_sun_billboard_bake();
bool sun_billboard_bake(math::vec3& outSunDirection);

bool shadow_draw_filter_active();
bool should_draw_shadow_caster(data::game_object* obj);
bool drawlist_has_visible_shadow_casters(::scene::visual::drawlist* drwlst);
void begin_shadow_draw_filter(light* lght,
                              shadow_pass_type passType,
                              const geom::frustrum* frustum,
                              const shadow_reach* reach = NULL);
void end_shadow_draw_filter();
void apply_light_shadow_visibility(light* lght, shadow_pass_type passType);
void prepare_shadow_caster_visibility(light* lght, shadow_pass_type passType);
void prepare_shadow_caster_visibility_frustum(light* lght,
                                              shadow_pass_type passType,
                                              const geom::frustrum& frustum,
                                              const shadow_reach* reach = NULL);
void update_light_caster_invalidation(light* lght);
void cull_drawables_for_shadow_pass(scene* scene,
                                    light* lght,
                                    ::scene::camera* viewCamForSun = NULL,
                                    shadow_pass_type passType = SHADOW_PASS_ALL,
                                    bool useProjectorFrustum = false);
void finish_static_shadow_draw(scene* scene, light* lght, ::scene::camera* viewCam);

bool bake_omni_static_shadow(scene* scene,
                             light* lght,
                             gl::framebuffer* shadowFb,
                             float dt,
                             float t);

void bake_spot_static_shadow(scene* scene,
                             light* lght,
                             gl::framebuffer* shadowFb,
                             float dt,
                             float t);

void bake_dynamic_shadow(scene* scene,
                         light* lght,
                         gl::framebuffer* shadowFb,
                         float dt,
                         float t);

void bake_sun_cascaded_shadow_map(scene* scene,
                                  light* lght,
                                  const math::vec3& sunDirection,
                                  gl::texture* depthTex,
                                  gl::framebuffer* shadowFb,
                                  shadow_pass_type passType,
                                  bool finalizeStatic,
                                  float dt,
                                  float t);

bool is_light_affecting_view(scene* scene, light* lght);

bool is_light_scheduled_active(scene* scene, light* lght);

void copy_shadow_depth(gl::texture* src, gl::texture* dst);


void apply_shadow_pass_cull_state();
void begin_shadow_depth_pass();
void end_shadow_depth_pass();
void restore_shadow_framebuffer();

void draw_lights_debug(scene* scene);

} // namespace scene

#endif
