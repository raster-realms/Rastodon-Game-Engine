#include "./draw_state.h"

void
reset_gbuffer_color_masks(rend::context_ifc* ctx)
{
  const int drawBufferCount =
#ifdef ENV_MODE_DEBUG
    5;
#else
    4;
#endif
  for (int i = 0; i < drawBufferCount; ++i) {
    ctx->set_color_mask_draw_buffer(i, true, true, true, true);
  }
}

void
restore_geometry_draw_state(rend::context_ifc* ctx)
{
  ctx->set_blend(false);
  ctx->set_depth_test(true);
  ctx->set_depth_mask(true);
  ctx->set_depth_func(rend::depth_func::DEPTHFUNC_LESS);
  reset_gbuffer_color_masks(ctx);
  ctx->set_color_mask(true, true, true, true);
}

void
restore_default_draw_state(rend::context_ifc* ctx)
{
  ctx->set_blend(true);
  ctx->set_blend_func(rend::blend_factor::BLEND_SRC_ALPHA,
                      rend::blend_factor::BLEND_ONE_MINUS_SRC_ALPHA);
  ctx->set_blend_color(1.0f, 1.0f, 1.0f, 1.0f);
  ctx->set_depth_test(false);
  reset_gbuffer_color_masks(ctx);
  ctx->set_color_mask(true, true, true, true);
}
