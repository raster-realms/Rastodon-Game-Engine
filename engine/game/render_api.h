#ifndef ENGINE_GAME_RENDER_API_H_
#define ENGINE_GAME_RENDER_API_H_

#include "./render_context_ifc.h"

class deferred_render_ctx;

deferred_render_ctx* as_deferred_render_ctx(render_context_ifc* ctx);

#endif
