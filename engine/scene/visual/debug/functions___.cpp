#ifdef ENV_MODE_DEBUG

#include <GL/glew.h>
#include <engine/rend/rend.h>

#include "../../scene.h"
#include "./functions.h"

// #include "../../../data/assets/assets.h"
#include "../../../data/objects.h"
#include "../../../game/game.h"
#include "../../../settings.h"
#include "./enums.h"


namespace scene {
namespace visual {
namespace debug {

math::vec4 debug_editor_params = math::vec4(0.0f);

static structs::list<::scene::visual::drawable_instance*>
  debug_drawable_instances;

static bool debug_initialized = false;

static bool
debug_geom_enabled()
{
  return global_settings != NULL &&
         global_settings->rendering.draw_debug_geometry;
}

static ::scene::visual::drawlist drawlists__[2][6] = {
  { ::scene::visual::drawlist(::scene::visual::debug::debug_box::instance(),
                            NULL,
                            400),
    ::scene::visual::drawlist(::scene::visual::debug::debug_empty::instance(),
                            NULL,
                            400),
    ::scene::visual::drawlist(::scene::visual::debug::debug_frustrum::instance(),
                            NULL,
                            400),
    ::scene::visual::drawlist(::scene::visual::debug::debug_line::instance(),
                            NULL,
                            400),
    ::scene::visual::drawlist(::scene::visual::debug::debug_point::instance(),
                            NULL,
                            400),
    ::scene::visual::drawlist(::scene::visual::debug::debug_triangle::instance(),
                            NULL,
                            400) },
  { ::scene::visual::drawlist(::scene::visual::debug::debug_box::instance(),
                            NULL,
                            400),
    ::scene::visual::drawlist(::scene::visual::debug::debug_empty::instance(),
                            NULL,
                            400),
    ::scene::visual::drawlist(::scene::visual::debug::debug_frustrum::instance(),
                            NULL,
                            400),
    ::scene::visual::drawlist(::scene::visual::debug::debug_line::instance(),
                            NULL,
                            400),
    ::scene::visual::drawlist(::scene::visual::debug::debug_point::instance(),
                            NULL,
                            400),
    ::scene::visual::drawlist(::scene::visual::debug::debug_triangle::instance(),
                            NULL,
                            400) },
};

namespace {

struct batched_line_bucket
{
  structs::list<math::vec3> verts;
  math::vec4 color;
  float width;
  bool grid;
};

static const int MAX_LINE_BATCH_SLOTS = 24;
static batched_line_bucket s_line_batches[2][MAX_LINE_BATCH_SLOTS];
static int s_line_batch_used[2] = { 0, 0 };
static rend::VertexLayoutHandle s_batch_layout = rend::INVALID_VERTEX_LAYOUT;
static rend::BufferHandle s_batch_vbo = rend::INVALID_BUFFER;
static rend::BufferHandle s_batch_assoc_vbo = rend::INVALID_BUFFER;
static rend::BufferHandle s_batch_inst_vbo = rend::INVALID_BUFFER;
static bool s_batch_gl_ready = false;

static void
bind_batch_identity_instance(rend::context_ifc* ctx)
{
  ::scene::visual::drawable_instance::datactx inst;
  inst.m_clip = math::vec4(0.0f);
  inst.m_params = math::vec4(0.0f);
#ifdef ENV_MODE_DEBUG
  inst.m_editor_params = math::vec4(0.0f, 0.0f, 0.0f, 1.0f);
#endif

  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, s_batch_inst_vbo);
  ctx->buffer_data(rend::buffer_target::BUFTARGET_VERTEX,
                   sizeof(inst),
                   &inst,
                   rend::buffer_usage::BUFUSAGE_STATIC);

  const _size base = 2;
  const _size stride = sizeof(::scene::visual::drawable_instance::datactx);

#define mDBG_INST_ATTR(loc, comps, member)                                     \
  ctx->enable_vertex_attrib_array(base + (loc));                               \
  ctx->vertex_attrib_pointer(base + (loc),                                     \
                             (comps),                                          \
                             rend::attribute_type::ATTRTYPE_FLOAT,                        \
                             false,                                            \
                             (uint32)stride,                                   \
                             offsetof(::scene::visual::drawable_instance::datactx,\
                                      member));                                \
  ctx->vertex_attrib_divisor(base + (loc), 1);

#define mDBG_INST_ATTR_OFF(loc, comps, byteOff)                                \
  ctx->enable_vertex_attrib_array(base + (loc));                               \
  ctx->vertex_attrib_pointer(base + (loc),                                     \
                             (comps),                                          \
                             rend::attribute_type::ATTRTYPE_FLOAT,                        \
                             false,                                            \
                             (uint32)stride,                                   \
                             (byteOff));                                       \
  ctx->vertex_attrib_divisor(base + (loc), 1);

  mDBG_INST_ATTR(::scene::visual::drawable_instance::TR_POS, 3, m_pos);
  mDBG_INST_ATTR(::scene::visual::drawable_instance::TR_SCL0, 3, m_scale);
  mDBG_INST_ATTR_OFF(::scene::visual::drawable_instance::TR_SCL1,
                     3,
                     offsetof(::scene::visual::drawable_instance::datactx, m_scale) +
                       sizeof(float) * 3);
  mDBG_INST_ATTR_OFF(::scene::visual::drawable_instance::TR_SCL2,
                     3,
                     offsetof(::scene::visual::drawable_instance::datactx, m_scale) +
                       sizeof(float) * 6);
  mDBG_INST_ATTR(::scene::visual::drawable_instance::TR_ROT, 4, m_rot);
  mDBG_INST_ATTR(::scene::visual::drawable_instance::TR_CLIP, 4, m_clip);
  mDBG_INST_ATTR(::scene::visual::drawable_instance::TR_PARAMS, 4, m_params);
#ifdef ENV_MODE_DEBUG
  mDBG_INST_ATTR(::scene::visual::drawable_instance::TR_EDITOR_PARAMS,
                 4,
                 m_editor_params);
#endif
#undef mDBG_INST_ATTR
#undef mDBG_INST_ATTR_OFF
}

static void
ensure_batch_line_gl()
{
  if (s_batch_gl_ready) {
    return;
  }

  rend::context_ifc* ctx = rend::context();
  ASSERT(ctx != NULL);

  s_batch_layout = ctx->create_vertex_layout();
  ctx->bind_vertex_layout(s_batch_layout);
  s_batch_vbo =
    ctx->create_buffer(rend::buffer_target::BUFTARGET_VERTEX, rend::buffer_usage::BUFUSAGE_STREAM, 0, NULL);
  s_batch_assoc_vbo =
    ctx->create_buffer(rend::buffer_target::BUFTARGET_VERTEX, rend::buffer_usage::BUFUSAGE_STREAM, 0, NULL);
  s_batch_inst_vbo =
    ctx->create_buffer(rend::buffer_target::BUFTARGET_VERTEX, rend::buffer_usage::BUFUSAGE_STATIC, 0, NULL);
  bind_batch_identity_instance(ctx);
  ctx->bind_vertex_layout(rend::INVALID_VERTEX_LAYOUT);
  s_batch_gl_ready = true;
}

static void
release_batch_line_gl()
{
  if (!s_batch_gl_ready) {
    return;
  }

  rend::context_ifc* ctx = rend::context();
  if (ctx != NULL) {
    rend::BufferHandle buffers[3] = {
      s_batch_vbo, s_batch_assoc_vbo, s_batch_inst_vbo
    };
    ctx->delete_buffers(3, buffers);
    rend::VertexLayoutHandle layout = s_batch_layout;
    ctx->delete_vertex_layouts(1, &layout);
  }

  s_batch_layout = rend::INVALID_VERTEX_LAYOUT;
  s_batch_vbo = rend::INVALID_BUFFER;
  s_batch_assoc_vbo = rend::INVALID_BUFFER;
  s_batch_inst_vbo = rend::INVALID_BUFFER;
  s_batch_gl_ready = false;
}

static void
clear_line_batches()
{
  for (int xi = 0; xi < 2; ++xi) {
    for (int bi = 0; bi < s_line_batch_used[xi]; ++bi) {
      s_line_batches[xi][bi].verts.clear_size();
    }
    s_line_batch_used[xi] = 0;
  }
}

static bool
batch_color_eq(const math::vec4& a, const math::vec4& b)
{
  const float dx = a.x - b.x;
  const float dy = a.y - b.y;
  const float dz = a.z - b.z;
  return (dx * dx + dy * dy + dz * dz) < 1e-8f;
}

static batched_line_bucket&
line_batch_for(const bool xray,
               const math::vec4& color,
               const float width,
               const bool grid)
{
  const int xi = xray ? 1 : 0;
  for (int bi = 0; bi < s_line_batch_used[xi]; ++bi) {
    batched_line_bucket& batch = s_line_batches[xi][bi];
    if (batch.width == width && batch.grid == grid &&
        batch_color_eq(batch.color, color)) {
      return batch;
    }
  }
  int slot = s_line_batch_used[xi];
  if (slot >= MAX_LINE_BATCH_SLOTS) {
    slot = MAX_LINE_BATCH_SLOTS - 1;
  } else {
    s_line_batch_used[xi] = slot + 1;
  }
  batched_line_bucket& batch = s_line_batches[xi][slot];
  batch.color = color;
  batch.width = width;
  batch.grid = grid;
  return batch;
}

static void
batch_world_line(const bool xray,
                 const math::vec4& color,
                 const float width,
                 const math::vec3& a,
                 const math::vec3& b,
                 const bool grid)
{
  batched_line_bucket& batch = line_batch_for(xray, color, width, grid);
  batch.verts.push_back(a);
  batch.verts.push_back(b);
}

static math::vec4
overlay_editor_params(const bool grid)
{
  return math::vec4(0.0f, grid ? -1.0f : 0.0f, 0.0f, 1.0f);
}

static void
flush_one_line_batch(batched_line_bucket& batch,
                     const math::mat4& projMatrix,
                     const math::mat4& viewMatrix,
                     const math::vec2& viewportVec,
                     const math::vec3& camPos)
{
  if (batch.verts.size() < 2 || game_instance == NULL ||
      game_instance->assets == NULL) {
    batch.verts.clear_size();
    return;
  }

  ::scene::visual::material** debugMaterial_ =
    game_instance->assets->materials_map["__debug_mat"];
  if (debugMaterial_ == NULL || *debugMaterial_ == NULL) {
    batch.verts.clear_size();
    return;
  }

  ensure_batch_line_gl();

  ::scene::visual::material* mat = *debugMaterial_;
  gl::shader* shad_ = mat->get_shader();
  if (shad_ == NULL) {
    batch.verts.clear_size();
    return;
  }
  shad_->set_active_program(gl::shader_program::PROGRAM_RENDERPASS);
  gl::shader_program* prog = shad_->active_program();
  if (prog == NULL) {
    batch.verts.clear_size();
    return;
  }

  prog->bind_render_uniforms(&projMatrix, &viewMatrix, &viewportVec, &camPos);
  prog->bind_clock();

  const _size line_color_locat_ =
    prog->cached_uniform_loc(cNPOS, "line_color");
  const _size trpos_locat__ =
    prog->cached_uniform_loc(gl::UL_DRAW_TR_POS, "tr_pos");
  const _size trrot_locat__ =
    prog->cached_uniform_loc(gl::UL_DRAW_TR_ROT, "tr_rot");
  const _size trscl_locat__ =
    prog->cached_uniform_loc(gl::UL_DRAW_TR_SCL, "tr_scl");
  const _size clipv_locat__ =
    prog->cached_uniform_loc(gl::UL_DRAW_CLIP, "clip_vec");
  const _size paramsv_locat__ =
    prog->cached_uniform_loc(gl::UL_DRAW_PARAMS, "params");

  if (trpos_locat__ != cNPOS) {
    gl::shader::uniform3f(trpos_locat__, math::vec3(0.0f));
  }
  if (trrot_locat__ != cNPOS) {
    gl::shader::uniform4f(trrot_locat__, math::vec4(0.0f, 0.0f, 0.0f, 1.0f));
  }
  if (trscl_locat__ != cNPOS) {
    const math::mat3 idScale(cVEC_ONE);
    gl::shader::uniform9f(trscl_locat__, idScale, false);
  }
  if (clipv_locat__ != cNPOS) {
    gl::shader::uniform4f(clipv_locat__, math::vec4(0.0f));
  }
  if (paramsv_locat__ != cNPOS) {
    gl::shader::uniform4f(paramsv_locat__, math::vec4(0.0f));
  }

#ifdef ENV_MODE_DEBUG
  const math::vec4 editorParams = overlay_editor_params(batch.grid);
  const _size edit_paramsv_locat__ =
    prog->cached_uniform_loc(gl::UL_DRAW_EDITOR_PARAMS, "editor_params");
  if (edit_paramsv_locat__ != cNPOS) {
    gl::shader::uniform4f(edit_paramsv_locat__, editorParams);
  }
  const _size pickPassLoc = prog->get_uniform_locat("u_editor_pick_pass");
  if (pickPassLoc != cNPOS) {
    gl::shader::uniform1i(pickPassLoc, ::scene::g_gpu_pick_pass_active ? 1 : 0);
  }
#endif

  const float drawWidth = math::fmax(batch.width, 1.0f);
  rend::context_ifc* ctx = rend::context();
#ifdef ENV_MODE_DEBUG
  {
    ::scene::visual::drawable_instance::datactx inst;
    inst.m_clip = math::vec4(0.0f);
    inst.m_params = math::vec4(0.0f);
    inst.m_editor_params = editorParams;
    ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, s_batch_inst_vbo);
    ctx->buffer_data(rend::buffer_target::BUFTARGET_VERTEX,
                     sizeof(inst),
                     &inst,
                     rend::buffer_usage::BUFUSAGE_STATIC);
  }
#endif
  ctx->set_line_width(drawWidth);
  if (line_color_locat_ != cNPOS) {
    gl::shader::uniform3f(line_color_locat_, batch.color.xyz());
  }

  const _size vertCount = batch.verts.size();
  ctx->bind_vertex_layout(s_batch_layout);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, s_batch_vbo);
  ctx->buffer_data(rend::buffer_target::BUFTARGET_VERTEX,
                   vertCount * sizeof(math::vec3),
                   batch.verts.data(),
                   rend::buffer_usage::BUFUSAGE_STREAM);
  ctx->enable_vertex_attrib_array(0);
  ctx->vertex_attrib_divisor(0, 0);
  ctx->vertex_attrib_pointer(0, 3, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  static structs::list<float> assoc;
  if (assoc.size() < vertCount) {
    const _size old = assoc.size();
    assoc.resize(vertCount);
    for (_size ai = old; ai < vertCount; ++ai) {
      assoc[ai] = -1.0f;
    }
  }
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, s_batch_assoc_vbo);
  ctx->buffer_data(rend::buffer_target::BUFTARGET_VERTEX,
                   vertCount * sizeof(float),
                   assoc.data(),
                   rend::buffer_usage::BUFUSAGE_STREAM);
  ctx->enable_vertex_attrib_array(1);
  ctx->vertex_attrib_divisor(1, 0);
  ctx->vertex_attrib_pointer(1, 1, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);

  ctx->draw_arrays_instanced(
    rend::primitive_type::PRIM_LINES, 0, (int32)vertCount, 1);
  ctx->bind_vertex_layout(rend::INVALID_VERTEX_LAYOUT);

  batch.verts.clear_size();
}

static void
flush_batched_lines(const bool xray,
                    const math::mat4& projMatrix,
                    const math::mat4& viewMatrix,
                    const math::vec2& viewportVec,
                    const math::vec3& camPos,
                    const int gridMode = -1)
{
  const int xi = xray ? 1 : 0;
  for (int bi = 0; bi < s_line_batch_used[xi]; ++bi) {
    if (gridMode >= 0 &&
        (s_line_batches[xi][bi].grid ? 1 : 0) != gridMode) {
      continue;
    }
    flush_one_line_batch(s_line_batches[xi][bi],
                         projMatrix,
                         viewMatrix,
                         viewportVec,
                         camPos);
  }
}

} // namespace

void
init_debug_visuals()
{
  if (debug_initialized) {
    return;
  }

  // link debug material
  ::scene::visual::material** debugMaterial_ =
    game_instance->assets->materials_map["__debug_mat"];
  ASSERT(debugMaterial_ != NULL);

  ::scene::visual::debug::debug_empty::instance()->add_material_ref(
    *debugMaterial_);
  ::scene::visual::debug::debug_box::instance()->add_material_ref(
    *debugMaterial_);
  ::scene::visual::debug::debug_line::instance()->add_material_ref(
    *debugMaterial_);
  ::scene::visual::debug::debug_point::instance()->add_material_ref(
    *debugMaterial_);
  ::scene::visual::debug::debug_triangle::instance()->add_material_ref(
    *debugMaterial_);
  ::scene::visual::debug::debug_frustrum::instance()->add_material_ref(
    *debugMaterial_);

  // init debug drawables
  ::scene::visual::debug::debug_box::instance()->init();
  ::scene::visual::debug::debug_empty::instance()->init();
  ::scene::visual::debug::debug_frustrum::instance()->init();
  ::scene::visual::debug::debug_line::instance()->init();
  ::scene::visual::debug::debug_point::instance()->init();
  ::scene::visual::debug::debug_triangle::instance()->init();

  for (int cat = 0; cat < 2; cat++) {
    for (int j = 0; j < 6; j++) {
      drawlists__[cat][j].call_on_instance_draw = true;
    }
  }

  // TODO: DO NOT extract the debug billboard definition to the editor. Leave it
  // here, but deal with it later.. link billboard plane material
  /*
  ::scene::visual::material** debugMaterialBillboard_=
  settings->global_memstore.materials_map["vv__debugMaterialBillboard"];
  ASSERT(debugMaterialBillboard_ != NULL);

  ::scene::visual::debug::DEBUGBILLBOARD::planeMesh= new ::scene::visual::plane(
    "DEBUG_BILLBOARD_PLANE_MESH__"
    , 0.025
    , *debugMaterialBillboard_
  );
  */
  debug_initialized = true;
}

void
uninit_debug_visuals()
{
  release_batch_line_gl();
  ::scene::visual::debug::debug_box::instance()->uninit();
  ::scene::visual::debug::debug_empty::instance()->uninit();
  ::scene::visual::debug::debug_frustrum::instance()->uninit();
  ::scene::visual::debug::debug_line::instance()->uninit();
  ::scene::visual::debug::debug_point::instance()->uninit();
  ::scene::visual::debug::debug_triangle::instance()->uninit();
  debug_initialized = false;
}

void
end_frame()
{
  ASSERT(debug_initialized);
  for (int cat = 0; cat < 2; cat++) {
    for (int drwi = 0; drwi < (int)debug_type::NUM_DEBUGS; drwi++) {
      drawlists__[cat][drwi].reset();
    }
  }

  for (int di = 0; di < debug_drawable_instances.size(); di++) {
    mSAFE_DELETE(debug_drawable_instances[di]);
  }
  debug_drawable_instances.clear_size();
  clear_line_batches();
}

#ifdef ENV_MODE_DEBUG
static void
apply_debug_pick_ctx(debug_instance* inst,
                     const debug_draw_flags draw_flags = debug_draw_flags::NONE)
{
  if (inst == NULL) {
    return;
  }
  const bool no_selection_tint =
    has_debug_draw_flag(draw_flags, debug_draw_flags::NO_SELECTION_TINT);
  const bool no_gpu_pick =
    has_debug_draw_flag(draw_flags, debug_draw_flags::NO_GPU_PICK);
  const bool grid_overlay =
    has_debug_draw_flag(draw_flags, debug_draw_flags::GRID_BACKGROUND);

  inst->ctx = NULL;
  ::scene::visual::drawable_instance::datactx* data = inst->dataobj();
  if (data == NULL) {
    return;
  }
  if (no_selection_tint && no_gpu_pick) {
    data->m_editor_params =
      math::vec4(0.0f, grid_overlay ? -1.0f : 0.0f, 0.0f, 1.0f);
    return;
  }

  data->m_editor_params = debug_editor_params;
  if (no_selection_tint) {
    data->m_editor_params.y = 0.0f;
  }
  if (no_gpu_pick) {
    data->m_editor_params.w = 1.0f;
    return;
  }

  data->m_editor_params.w = 0.0f;
  if (::scene::scene::active_scene != NULL && debug_editor_params.z > 0.5f) {
    const data::g_object_id oid(
      (_size)(debug_editor_params.z + 0.5f), ::scene::scene::active_scene);
    inst->ctx = ::scene::scene::active_scene->get_object_by_id(oid);
  }
  if (inst->ctx == NULL) {
    data->m_editor_params.w = 1.0f;
  }
}

static void
bind_debug_pick_uniforms(gl::shader* shad_)
{
  if (shad_ == NULL || shad_->active_program() == NULL) {
    return;
  }
  const bool pickPass = ::scene::g_gpu_pick_pass_active;
  gl::shader_program* prog = shad_->active_program();
  const _size pickPassLoc = prog->get_uniform_locat("u_editor_pick_pass");
  if (pickPassLoc != cNPOS) {
    gl::shader::uniform1i(pickPassLoc, pickPass ? 1 : 0);
  }
}
#endif

static void
draw_debug_list(::scene::visual::drawlist& list,
                ::scene::camera* active_camera,
                const math::mat4& proj,
                const math::mat4& view,
                const math::vec2& viewport)
{
  gl::shader* shad_ = NULL;
  list.bind_material(gl::shader_program::PROGRAM_RENDERPASS, 0, shad_);
  if (shad_ == NULL) {
    return;
  }
  gl::shader_program* prog = shad_->active_program();
  if (prog == NULL) {
    return;
  }
  prog->bind_render_uniforms(&proj, &view, &viewport, &active_camera->pos());
  prog->bind_clock();
#ifdef ENV_MODE_DEBUG
  bind_debug_pick_uniforms(shad_);
#endif
  list.draw(gl::shader_program::PROGRAM_RENDERPASS, 0);
}

void
debug_draw()
{
  ::scene::visual::drawlist::reset_drawing();
  if (::scene::scene::active_scene == NULL ||
      ::scene::scene::active_scene->active_camera == NULL) {
    return;
  }
  ::scene::camera* active_camera = ::scene::scene::active_scene->active_camera;
  math::mat4 last_projMatrix =
    active_camera
      ->get_projection_mat4(); // math::mat4();//active_camera->getProjection();
  math::mat4 last_viewMatrix =
    active_camera
      ->get_view_mat4(); // math::mat4();//active_camera->getViewMatrix();
  int vp[4] = { 0, 0, 0, 0 };
  rend::context()->get_viewport(vp);
  math::vec2 last_viewportVec =
    math::vec2((float)vp[2], math::fmax(1.0f, (float)vp[3]));
  if ((last_viewportVec.x < 1.0f || last_viewportVec.y < 1.0f) &&
      game_instance != NULL && game_instance->graphics != NULL) {
    last_viewportVec =
      math::vec2((float)game_instance->graphics->screen_width(),
                 math::fmax(1.0f, (float)game_instance->graphics->screen_height()));
  }

  /*
  ::scene::visual::material** debugMaterial_=
  settings->global_memstore.materials_map["__debugMaterial"];
  ASSERT(debugMaterial_ != NULL);
  (*debugMaterial_)->get_shader()->set_active_program(gl::shader_program::PROGRAM_RENDERPASS);
  static GLuint debug_num_trans_locat=
  (*debugMaterial_)->get_shader()->active_program()->get_uniform_locat("debug_numtrans");
  */

#ifdef ENV_MODE_DEBUG
  const bool pickPass = ::scene::g_gpu_pick_pass_active;
#else
  const bool pickPass = false;
#endif

  rend::context_ifc* dbgCtx = rend::context();

  if (!pickPass) {
    dbgCtx->set_blend(false);
    dbgCtx->set_depth_mask(false);
    dbgCtx->set_polygon_offset(false, 0.0f, 0.0f);
    dbgCtx->set_depth_func(rend::depth_func::DEPTHFUNC_LEQUAL);

    dbgCtx->set_depth_test(true);
    for (int drwi = 0; drwi < (int)debug_type::NUM_DEBUGS; ++drwi) {
      draw_debug_list(drawlists__[0][drwi],
                      active_camera,
                      last_projMatrix,
                      last_viewMatrix,
                      last_viewportVec);
    }
    flush_batched_lines(false,
                        last_projMatrix,
                        last_viewMatrix,
                        last_viewportVec,
                        active_camera->pos(),
                        0);

    dbgCtx->set_depth_test(false);
    for (int drwi = 0; drwi < (int)debug_type::NUM_DEBUGS; ++drwi) {
      draw_debug_list(drawlists__[1][drwi],
                      active_camera,
                      last_projMatrix,
                      last_viewMatrix,
                      last_viewportVec);
    }
    flush_batched_lines(true,
                        last_projMatrix,
                        last_viewMatrix,
                        last_viewportVec,
                        active_camera->pos());

    dbgCtx->set_depth_test(true);
    flush_batched_lines(false,
                        last_projMatrix,
                        last_viewMatrix,
                        last_viewportVec,
                        active_camera->pos(),
                        1);

    dbgCtx->set_depth_mask(true);
    ::scene::visual::drawlist::reset_drawing();
    return;
  }

  dbgCtx->set_depth_func(rend::depth_func::DEPTHFUNC_LESS);
  dbgCtx->set_polygon_offset(true, -2.0f, -2.0f);
  dbgCtx->set_depth_test(true);
  dbgCtx->set_depth_mask(true);

  for (int drwi = 0; drwi < (int)debug_type::NUM_DEBUGS; drwi++) {
    draw_debug_list(drawlists__[0][drwi],
                    active_camera,
                    last_projMatrix,
                    last_viewMatrix,
                    last_viewportVec);
  }

  flush_batched_lines(false,
                      last_projMatrix,
                      last_viewMatrix,
                      last_viewportVec,
                      active_camera->pos());

  dbgCtx->set_polygon_offset(false, 0.0f, 0.0f);
  dbgCtx->set_depth_test(false);

  for (int drwi = 0; drwi < (int)debug_type::NUM_DEBUGS; drwi++) {
    draw_debug_list(drawlists__[1][drwi],
                    active_camera,
                    last_projMatrix,
                    last_viewMatrix,
                    last_viewportVec);
  }

  flush_batched_lines(true,
                      last_projMatrix,
                      last_viewMatrix,
                      last_viewportVec,
                      active_camera->pos());

  dbgCtx->set_depth_test(true);
  dbgCtx->set_depth_mask(true);

  ::scene::visual::drawlist::reset_drawing();
}

structs::string
constr_dbg_name(const structs::string& pref)
{
  return ""; // debug_objects.generate_new_object_name(pref + "_ebi");
}

void
create_debug_obj(const structs::string& namepref, debug_instance* drawbl)
{
  ASSERT(drawbl != NULL);
}

void
draw_point(const math::vec3& pos,
           const float pntsize,
           bool xray,
           const math::vec4& color,
           const debug_draw_flags draw_flags)
{
  if (!debug_geom_enabled()) {
    return;
  }
  debug_instance* pnt_ = new debug_instance(
    debug_type::POINT, drawlists__[(int)xray][(int)debug_type::POINT]);
  pnt_->line_width = pntsize;
  pnt_->line_color = color;
  debug_drawable_instances.push_back(pnt_);
  debug_point::update_instance(pnt_, pos);
#ifdef ENV_MODE_DEBUG
  apply_debug_pick_ctx(pnt_, draw_flags);
#endif
}

namespace {

static const math::vec3 cUNIT_BOX_CORNERS[8] = {
  math::vec3(-1.0f, -1.0f, -1.0f),
  math::vec3(1.0f, 1.0f, 1.0f),
  math::vec3(-1.0f, 1.0f, 1.0f),
  math::vec3(1.0f, -1.0f, 1.0f),
  math::vec3(-1.0f, -1.0f, 1.0f),
  math::vec3(1.0f, 1.0f, -1.0f),
  math::vec3(-1.0f, 1.0f, -1.0f),
  math::vec3(1.0f, -1.0f, -1.0f),
};

static const int cUNIT_BOX_EDGES[12][2] = {
  {0, 6}, {0, 7}, {6, 5}, {7, 5}, {4, 3}, {4, 2},
  {2, 1}, {3, 1}, {0, 4}, {7, 3}, {6, 2}, {5, 1},
};

void
draw_box_edges(const math::basis& bas,
               const float pntsize,
               const bool xray,
               const math::vec4& color)
{
  for (int ei = 0; ei < 12; ei++) {
    const int ai = cUNIT_BOX_EDGES[ei][0];
    const int bi = cUNIT_BOX_EDGES[ei][1];
    draw_line(bas,
              cUNIT_BOX_CORNERS[ai],
              cUNIT_BOX_CORNERS[bi],
              pntsize,
              xray,
              color);
  }
}

} // namespace

void
draw_box(const math::basis& bas,
         const float pntsize,
         bool xray,
         const math::vec4& color)
{
  draw_box_edges(bas, pntsize, xray, color);
}

void
draw_box(const math::vec3& vmin,
         const math::vec3& vmax,
         const float pntsize,
         bool xray,
         const math::vec4& color)
{
  math::basis bas = math::basis();
  bas.set_pos((vmin + vmax) * 0.5f);
  bas.set_scale((vmax - vmin) * 0.5f);
  draw_box_edges(bas, pntsize, xray, color);
}

void
draw_line(const math::vec3& v1,
          const math::vec3& v2,
          const float pntsize,
          bool xray,
          const math::vec4& color,
          const debug_draw_flags draw_flags)
{
  if (!debug_geom_enabled()) {
    return;
  }
  const bool useBatch = true;
  if (useBatch) {
    batch_world_line(
      xray,
      color,
      pntsize,
      v1,
      v2,
      has_debug_draw_flag(draw_flags, debug_draw_flags::GRID_BACKGROUND));
    return;
  }
  debug_instance* line_ = new debug_instance(
    debug_type::line, drawlists__[(int)xray][(int)debug_type::line]);
  line_->line_width = pntsize;
  line_->line_color = color;
  debug_line::update_instance(line_, v1, v2);
  debug_drawable_instances.push_back(line_);
#ifdef ENV_MODE_DEBUG
  apply_debug_pick_ctx(line_, draw_flags);
#endif
}

void
draw_line(const math::basis& bas,
          const math::vec3& v1,
          const math::vec3& v2,
          const float pntsize,
          bool xray,
          const math::vec4& color,
          const debug_draw_flags draw_flags)
{
  if (!debug_geom_enabled()) {
    return;
  }
  const bool useBatch = true;
  if (useBatch) {
    batch_world_line(
      xray,
      color,
      pntsize,
      bas.transf_vec(v1),
      bas.transf_vec(v2),
      has_debug_draw_flag(draw_flags, debug_draw_flags::GRID_BACKGROUND));
    return;
  }
  debug_instance* line_ = new debug_instance(
    debug_type::line, drawlists__[(int)xray][(int)debug_type::line]);
  line_->line_width = pntsize;
  line_->line_color = color;
  debug_line::update_instance(line_, v1, v2);
  line_->dataobj()->set_from_basis(bas);
  debug_drawable_instances.push_back(line_);
#ifdef ENV_MODE_DEBUG
  apply_debug_pick_ctx(line_, draw_flags);
#endif
}

void
draw_lines(const math::vec3* segments,
           int lineCount,
           const float pntsize,
           bool xray,
           const math::vec4& color)
{
  if (!debug_geom_enabled() || segments == NULL || lineCount <= 0) {
    return;
  }

  batched_line_bucket& batch = line_batch_for(xray, color, pntsize, false);
  batch.verts.reserve(batch.verts.size() + (_size)lineCount * 2u);
  for (int li = 0; li < lineCount; ++li) {
    batch.verts.push_back(segments[li * 2 + 0]);
    batch.verts.push_back(segments[li * 2 + 1]);
  }
}

void
draw_basis(const math::basis& bas, const float pntsize, bool xray)
{
  const math::vec3 origin(0.0f, 0.0f, 0.0f);
  draw_line(bas,
            origin,
            math::vec3(1.0f, 0.0f, 0.0f),
            pntsize,
            xray,
            cCOLOR_RED);
  draw_line(bas,
            origin,
            math::vec3(0.0f, 1.0f, 0.0f),
            pntsize,
            xray,
            cCOLOR_GREEN);
  draw_line(bas,
            origin,
            math::vec3(0.0f, 0.0f, 1.0f),
            pntsize,
            xray,
            cCOLOR_BLUE);
}

void
draw_vec(const math::vec3& v1,
         const math::vec3& v2,
         const float pntsize,
         bool xray,
         const math::vec4& color)
{
  math::vec3 l1end = v1 + (v2 - v1) * 0.9f;
  draw_line(v1, l1end, pntsize, xray, color);
  draw_line(l1end, v2, pntsize * 2.5, xray, color);
}

void
draw_triangle(const math::vec3& v1,
              const math::vec3& v2,
              const math::vec3& v3,
              const math::basis& bas,
              const float pntsize,
              bool xray,
              const math::vec4& color)
{
  draw_line(bas, v1, v2, pntsize, xray, color);
  draw_line(bas, v2, v3, pntsize, xray, color);
  draw_line(bas, v3, v1, pntsize, xray, color);
}

void
draw_circle(const math::basis& bas,
            const float rad,
            const int32 nsegm,
            const float pntsize,
            bool xray,
            const math::vec4& color)
{
  ASSERT(nsegm > 0);
  const float dphi_deg = 360 / nsegm;
  float phi = 0.0f;
  float sin_ = 0.0f, cos_ = 1.0f;
  for (int i = 0; i < nsegm; ++i) {
    const math::vec3 veca(rad * cos_, rad * sin_, 0.0f);
    phi += dphi_deg;
    if (phi > 360.0f) {
      phi = 0.0f;
    }
    math::fast_sincos(phi * cDEG2RAD, &sin_, &cos_);
    const math::vec3 vecb(rad * cos_, rad * sin_, 0.0f);

    draw_line(bas, veca, vecb, pntsize, xray, color);
  }
}

void
draw_sphere(const math::basis& bas,
            const float rad,
            const int32 nsegm,
            const float pntsize,
            bool xray,
            const math::vec4& color)
{
  ASSERT(nsegm > 0);
  const float dphi_deg = 360 / nsegm;
  float phi = 0.0f;
  float sin_ = 0.0f, cos_ = 1.0f;
  for (int i = 0; i < nsegm; ++i) {
    const math::vec3 veca(rad * cos_, rad * sin_, 0.0f);
    phi += dphi_deg;
    if (phi > 360.0f) {
      phi = 0.0f;
    }
    math::fast_sincos(phi * cDEG2RAD, &sin_, &cos_);
    const math::vec3 vecb(rad * cos_, rad * sin_, 0.0f);

    draw_line(bas, veca, vecb, pntsize, xray, color);
    const math::vec3 vecaXZ(veca.x, 0.0f, veca.y), vecbXZ(vecb.x, 0.0f, vecb.y);
    draw_line(bas, vecaXZ, vecbXZ, pntsize, xray, color);
    const math::vec3 vecaYZ(0.0f, veca.x, veca.y), vecbYZ(0.0f, vecb.x, vecb.y);
    draw_line(bas, vecaYZ, vecbYZ, pntsize, xray, color);
  }
}

void
draw_cone(const math::basis& bas,
          const float rad,
          const float height,
          const int32 nsegm,
          const float pntsize,
          bool xray,
          const math::vec4& color)
{
  ASSERT(nsegm > 0);
  const float dphi_deg = 360 / nsegm;
  float phi = 0.0f;
  float sin_ = 0.0f, cos_ = 1.0f;
  const math::vec3 tip = cGLOBAL_VEC_UP * height;
  for (int i = 0; i < nsegm; ++i) {
    const math::vec3 veca(rad * cos_, rad * sin_, 0.0f);
    phi += dphi_deg;
    if (phi > 360.0f) {
      phi = 0.0f;
    }
    math::fast_sincos(phi * cDEG2RAD, &sin_, &cos_);
    const math::vec3 vecb(rad * cos_, rad * sin_, 0.0f);

    draw_line(bas, veca, vecb, pntsize, xray, color);
    draw_line(bas, veca, tip, pntsize, xray, color);
  }
}

void
draw_cylinder(const math::basis& bas,
              const float rad,
              const float height,
              const int32 nsegm,
              const float pntsize,
              bool xray,
              const math::vec4& color)
{
  ASSERT(nsegm > 0);
  const float dphi_deg = 360 / nsegm;
  float phi = 0.0f;
  float sin_ = 0.0f, cos_ = 1.0f;
  const math::vec3 longedge = cGLOBAL_VEC_UP * height;
  for (int i = 0; i < nsegm; ++i) {
    const math::vec3 veca(rad * cos_, rad * sin_, 0.0f);
    phi += dphi_deg;
    if (phi > 360.0f) {
      phi = 0.0f;
    }
    math::fast_sincos(phi * cDEG2RAD, &sin_, &cos_);
    const math::vec3 vecb(rad * cos_, rad * sin_, 0.0f);

    draw_line(bas, veca, vecb, pntsize, xray, color);
    draw_line(bas, veca, veca + longedge, pntsize, xray, color);
    draw_line(bas, veca + longedge, vecb + longedge, pntsize, xray, color);
  }
}

static void
draw_frustrum_edges(const math::vec3* nearCorners,
                    const math::vec3* farCorners,
                    const float pntsize,
                    const bool xray,
                    const math::vec4& color)
{
  for (int i = 0; i < 4; ++i) {
    const int n = (i + 1) % 4;
    draw_line(nearCorners[i], nearCorners[n], pntsize, xray, color);
    draw_line(farCorners[i], farCorners[n], pntsize, xray, color);
    draw_line(nearCorners[i], farCorners[i], pntsize, xray, color);
  }
}

void
draw_frustrum(const math::basis& bas,
              const float fovDeg,
              const float znear,
              const float zfar,
              const float pntsize,
              bool xray,
              const math::vec4& color)
{
  const float tanHalf = math::fast_tan(fovDeg * 0.5f * cDEG2RAD);
  const float nearExt = tanHalf * math::fmax(znear, 0.01f);
  const float farExt = tanHalf * math::fmax(zfar, 0.01f);
  auto corner = [&](const float dist, const float rx, const float ry) {
    return bas.pos() + bas.dir() * dist + bas.right() * rx + bas.up() * ry;
  };

  math::vec3 nearCorners[4] = {
    corner(znear, -nearExt, -nearExt),
    corner(znear, nearExt, -nearExt),
    corner(znear, nearExt, nearExt),
    corner(znear, -nearExt, nearExt),
  };
  math::vec3 farCorners[4] = {
    corner(zfar, -farExt, -farExt),
    corner(zfar, farExt, -farExt),
    corner(zfar, farExt, farExt),
    corner(zfar, -farExt, farExt),
  };
  draw_frustrum_edges(nearCorners, farCorners, pntsize, xray, color);
}

void
draw_oriented_frustum(const math::vec3& pos,
                      const math::vec3& dir,
                      const math::vec3& right,
                      const math::vec3& up,
                      const float fovDeg,
                      const float znear,
                      const float zfar,
                      const float pntsize,
                      bool xray,
                      const math::vec4& color)
{
  const float tanHalf = math::fast_tan(fovDeg * 0.5f * cDEG2RAD);
  const float nearExt = tanHalf * math::fmax(znear, 0.01f);
  const float farExt = tanHalf * math::fmax(zfar, 0.01f);
  auto corner = [&](const float dist, const float rx, const float ry) {
    return pos + dir * dist + right * rx + up * ry;
  };

  math::vec3 nearCorners[4] = {
    corner(znear, -nearExt, -nearExt),
    corner(znear, nearExt, -nearExt),
    corner(znear, nearExt, nearExt),
    corner(znear, -nearExt, nearExt),
  };
  math::vec3 farCorners[4] = {
    corner(zfar, -farExt, -farExt),
    corner(zfar, farExt, -farExt),
    corner(zfar, farExt, farExt),
    corner(zfar, -farExt, farExt),
  };
  draw_frustrum_edges(nearCorners, farCorners, pntsize, xray, color);
}

void
draw_ortho_frustrum(const math::basis& bas,
                      const float halfWidth,
                      const float halfHeight,
                      const float znear,
                      const float zfar,
                      const float pntsize,
                      bool xray,
                      const math::vec4& color)
{
  auto corner = [&](const float dist, const float rx, const float ry) {
    return bas.pos() + bas.dir() * dist + bas.right() * rx + bas.up() * ry;
  };

  math::vec3 nearCorners[4] = {
    corner(znear, -halfWidth, -halfHeight),
    corner(znear, halfWidth, -halfHeight),
    corner(znear, halfWidth, halfHeight),
    corner(znear, -halfWidth, halfHeight),
  };
  math::vec3 farCorners[4] = {
    corner(zfar, -halfWidth, -halfHeight),
    corner(zfar, halfWidth, -halfHeight),
    corner(zfar, halfWidth, halfHeight),
    corner(zfar, -halfWidth, halfHeight),
  };
  draw_frustrum_edges(nearCorners, farCorners, pntsize, xray, color);
}

/*
class debug_billboard: public ::scene::visual::billboard
{
public:
  enum debug_billboard_type
  {
      DEBUGBILLBOARD_SOUND= 0
    , DEBUGBILLBOARD_LIGHT= 1
    , DEBUGBILLBOARD_PARTICLES= 2
    , DEBUGBILLBOARD_OBJECT= 3
  };

  static ::scene::visual::plane_mesh* billboard_mesh;
  int debugbillboard_type;
  debug_billboard(structs::string& id, debug_billboard_type type);
  debug_billboard(const debug_billboard& oth);
  virtual void update(const float dt, const bool updateTransform=false);

  virtual void on_instanceDraw(::scene::visual::material* mat);

  mCLONEABLE(::scene::visual::debug::debug_billboard);
};


::scene::visual::plane_mesh* debug_billboard::billboard_mesh= NULL;

debug_billboard::debug_billboard(structs::string& id, debug_billboard_type type):
  ::scene::visual::billboard(id.cstr(), DEBUGBILLBOARD::planeMesh)
  , debugbillboard_type(type)
{}
debug_billboard::debug_billboard(const debug_billboard& oth):
  ::scene::visual::billboard(oth)
  , debugbillboard_type(oth.type)
{}

void debug_billboard::update(const float dt, const bool updateTransform)
{
  ASSERT(m_activeScene != NULL);
  ASSERT(m_activeScene->active_camera != NULL);
  if(m_activeScene->active_camera != NULL)
  {
    math::vec3 camface__pos= m_activeScene->active_camera->basis().pos();
    float z__= (basis.pos()- camface__pos).length();
    basis.setScale(math::vec3(z__));
  }
  ::scene::visual::BILLBOARD::update(dt, updateTransform);
}

void debug_billboard::on_instanceDraw(::scene::visual::material* mat)
{
  mSET_SHADER_BEGIN(mat->shader(),2);

  mSET_SHADER_UNIFORM(1f, 0, "texture_offset", (float)debugbillboard_type);
  mSET_SHADER_UNIFORM(1f, 1, "texture_frames", 4.0f);
  //mat.shader->uniform1f("texture_offset", (float)debugbillboard_type);
  //mat.shader->uniform1f("texture_frames", 4.0f);

  mSET_SHADER_END();

  ::scene::visual::BILLBOARD::on_instanceDraw(mat);
}*/

} // namespace debug
} // namespace visual
} // namespace scene

#endif