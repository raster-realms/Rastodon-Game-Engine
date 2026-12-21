#ifndef ENGINE_SCENE_SUN_LIGHT_H_
#define ENGINE_SCENE_SUN_LIGHT_H_

#include "platforms/gles/common/texture.h"
#include "../camera/camera.h"
#include "./light.h"

namespace scene {

static const int SUN_CASCADE_TILE_SIZE = 1024;

inline float
sun_shadow_cast_distance(const light* lght)
{
  if (lght == NULL) {
    return 200.0f;
  }
  // (as far as the game's last cascade split, when it set them)
  return math::fmax(math::fmax(lght->range * 4.0f, 200.0f), lght->sun_cascade_split_set[light::SUN_CASCADE_COUNT - 1]);
}

int sun_cascade_atlas_width();
int sun_cascade_atlas_height();

gl::texture* create_sun_cascade_atlas(const structs::string& name);

gl::texture* create_sun_probe_shadow_tex(const structs::string& name);

void compute_sun_cascade_splits(::scene::camera* viewCam,
                                float shadowDistance,
                                float outSplits[light::SUN_CASCADE_COUNT]);

void refresh_sun_cascade_splits_for_view(::scene::camera* viewCam, light* lght);

void refresh_sun_cascade_for_view(::scene::camera* viewCam,
                                  light* lght,
                                  const math::vec3& sunDir);

void sun_cascade_viewport(int cascade,
                          int& outX,
                          int& outY,
                          int& outW,
                          int& outH);

void bake_sun_cascaded_shadow(scene* scene,
                              light* lght,
                              const math::vec3& sunDirection,
                              gl::framebuffer* shadowFb,
                              float dt,
                              float t);

// the sun's static shadows over its world bounds (light::sun_world_*), trees
// and all, into light::sun_world_map; false if it has none set
bool bake_sun_world_shadow(scene* scene,
                           light* lght,
                           const math::vec3& sunDirection,
                           gl::framebuffer* shadowFb,
                           float dt,
                           float t);

bool bake_sun_bounds_probe_shadow(scene* scene,
                                  light* lght,
                                  const math::vec3& sunDirection,
                                  const math::vec3& boundsMin,
                                  const math::vec3& boundsMax,
                                  gl::texture* depthTex,
                                  gl::framebuffer* shadowFb,
                                  math::mat4& outProjView,
                                  float dt,
                                  float t);

} // namespace scene

#endif
