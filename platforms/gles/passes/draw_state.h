#ifndef ENGINE_GAME_PASSES_DRAW_STATE_H_
#define ENGINE_GAME_PASSES_DRAW_STATE_H_

#include <engine/rend/context.h>

// the draw state the render passes hand over to each other
void reset_gbuffer_color_masks(rend::context_ifc* ctx);
void restore_geometry_draw_state(rend::context_ifc* ctx);
void restore_default_draw_state(rend::context_ifc* ctx);

#endif
