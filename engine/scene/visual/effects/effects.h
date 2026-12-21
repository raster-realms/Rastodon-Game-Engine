#ifndef ENGINE_SCENE_VISUAL_EFFECTS_EFFECTS_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_EFFECTS_H_

#include "../../../math.h"

namespace gl {
class texture;
}

namespace scene {
class scene;
namespace visual {
class drawable;
namespace effects {

enum {
  EFFECTS_DRAW_DEFAULT = 0,
  EFFECTS_DRAW_DECALS_ONLY = 1
};

void init_effects_visuals();
void uninit_effects_visuals();
bool are_effects_visuals_ready();
void register_with_scene(scene* scene);
void unregister_from_scene(scene* scene);

void begin_particle_frame();
void end_particle_frame();
// freezes the effects where they are: no emitting, the particles not moving
// or ageing, the decals not fading (a game's pause; the engine's own
// game_paused keeps them running, for the editor's preview)
void set_effects_paused(bool paused);
bool effects_paused();
void prepare_billboard_draw();
// the billboard pool drawn into the current shadow pass while a sun bake is
// on (begin_sun_billboard_bake): its material has no shadow program, so the
// scene's shadow draw leaves it out
void draw_billboards_for_sun_bake();

void set_effects_draw_filter(int mode);
int effects_draw_filter();
void begin_deferred_decal_pass(gl::texture* pos, gl::texture* nrm);
void end_deferred_decal_pass();
gl::texture* deferred_decal_gbuffer_pos();
gl::texture* deferred_decal_gbuffer_normal();

bool is_effects_drawable(const drawable* drawableType);
bool is_decal_drawable(const drawable* drawableType);

} // namespace effects
} // namespace visual
} // namespace scene

#endif
