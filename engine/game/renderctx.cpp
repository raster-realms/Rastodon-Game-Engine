#include "../../physics/clock.h"
#include <engine/rend/gl_constants.h>
#include "../data/memstore/memstore.h"
#include "../scene/lights/light.h"
#include "../scene/lights/light_culling.h"
#include "../scene/lights/lightctl.h"
#include "../scene/lights/sun_light.h"
#include "../scene/visual/core/drawlist.h"
#include "../scene/visual/effects/effects.h"
#include "../scene/visual/effects/gi_probe_grid.h"
#ifdef ENV_MODE_DEBUG
#include "../scene/visual/debug/functions.h"
#endif
#include "../settings.h"
#include "./game.h"
#include "./passes/frame.h"
#include "./render_api.h"
#include <cstdio>
#include <cstring>

#include <engine/rend/helpers.h>

#include <engine/rend/rend_api.h>

// Helper functions.
static gl::texture*
create_depthmap(const structs::string& name,
                const uint32 twidth,
                const uint32 theight)
{
  gl::texture::tex_params textpar_ = gl::texture::tex_params(
    rend::consts::WRAP_CLAMP_TO_BORDER, rend::consts::WRAP_CLAMP_TO_BORDER, rend::consts::FILTER_NEAREST, rend::consts::FILTER_NEAREST);

#if ENV_PLATF == cENV_WEB
  gl::texture* tex = new gl::texture(name.cstr(),
                                     twidth,
                                     theight,
                                     rend::consts::DEPTH_COMPONENT,
                                     rend::consts::DEPTH_COMPONENT16,
                                     rend::consts::UNSIGNED_SHORT,
                                     textpar_);
#else
  gl::texture* tex = new gl::texture(name.cstr(),
                                     twidth,
                                     theight,
                                     rend::consts::DEPTH_COMPONENT,
                                     rend::consts::DEPTH_COMPONENT32F,
                                     rend::consts::FLOAT,
                                     textpar_);
#endif
  tex->configure_shadow_depth_sampler();
  return tex;
}

deferred_render_ctx*
as_deferred_render_ctx(render_context_ifc* ctx)
{
  return dynamic_cast<deferred_render_ctx*>(ctx);
}

deferred_render_ctx::deferred_render_ctx(const render_pipeline& pipeline)
  : m_pipeline(pipeline)
  // Frame buffers
  , fb_render(NULL)
  , fb_decals(NULL)
#ifdef ENV_MODE_DEBUG
  , fb_pick(NULL)
#endif
  , fb_shadow(NULL)
  , fb_screen(NULL)
  , fb_shadow_mask(NULL)
  // Shaders
  , shader_lights(NULL)
  , shader_shadow_mask(NULL)
  , shader_shadow_blur(NULL)
  , shader_ssao(NULL)
  , shader_blur(NULL)
  , shader_compose(NULL)
  , shader_fxaa(NULL)
  , shader_screen(NULL)
  // ui
  , ui(NULL)
  , main_font(NULL)
  , display(NULL)
  // Properties
  , width_screen(800)
  , height_screen(600)
  , present_to_display(true)
{
}

deferred_render_ctx::~deferred_render_ctx()
{

  // Frame buffers
  mSAFE_DELETE(fb_render);
  mSAFE_DELETE(fb_decals);
#ifdef ENV_MODE_DEBUG
  mSAFE_DELETE(fb_pick);
#endif
  mSAFE_DELETE(fb_shadow);
  mSAFE_DELETE(fb_screen);
  mSAFE_DELETE(fb_shadow_mask);

  // Shaders
  // mSAFE_DELETE(shader_lights);
  texturemaps_lights.clear();

  // mSAFE_DELETE(shader_ssao);
  texturemaps_ssao.clear();

  // mSAFE_DELETE(shader_blur);
  texturemaps_blur.clear();

  // mSAFE_DELETE(shader_screen);
  texturemaps_compose.clear();

  // anti-alising
  texturemaps_aa.clear();

  // mSAFE_DELETE(shader_screen);
  texturemaps_screen.clear();

  // ui
  mSAFE_DELETE(ui);
}

render_features
deferred_render_ctx::features() const
{
  render_features features = {};
  features.shadows = m_pipeline.has_pass("shadows");
  features.deferred = m_pipeline.has_pass("gbuffer");
  features.screenspace = true;
  features.gi_probes = m_pipeline.has_pass("gi_bake");
  if (global_settings != NULL) {
    features.gi_probes = features.gi_probes && global_settings->rendering.do_gi_probes;
  }
#ifdef ENV_MODE_DEBUG
  features.editor_pick = true;
#endif
  return features;
}

void
deferred_render_ctx::init(platf::display* display_)
{
  display = display_;
  init_resources();
}

::ui::ui*
deferred_render_ctx::get_ui()
{
  return ui;
}

gl::texture_font*
deferred_render_ctx::get_main_font()
{
  return main_font;
}

uint32
deferred_render_ctx::screen_width() const
{
  return width_screen;
}

uint32
deferred_render_ctx::screen_height() const
{
  return height_screen;
}

// what the pipeline file says, and over that what the game has set
render_look
deferred_render_ctx::active_look() const
{
  static const render_pipeline::pass none = render_pipeline::pass();
  const render_pipeline::pass* lights = m_pipeline.find_pass("lights");
  const render_pipeline::pass* compose = m_pipeline.find_pass("compose");
  lights = lights != NULL ? lights : &none;
  compose = compose != NULL ? compose : &none;

  render_look look;
  look.lambert_scale = lights->number("lambert_scale", 1.0f);
  look.ambient_light = lights->number("ambient_light", 0.0f);
  look.bloom_intensity = compose->number("bloom_intensity", 0.38f);
  look.exposure = compose->number("exposure", 1.0f);
  look.gamma = compose->number("gamma", 1.05f);
  if (global_settings == NULL) {
    return look;
  }
  const auto& set = global_settings->rendering;
  if (set.lambert_scale_override >= 0.0f) {
    look.lambert_scale = set.lambert_scale_override;
  }
  if (set.ambient_light_override >= 0.0f) {
    look.ambient_light = set.ambient_light_override;
  }
  if (set.bloom_intensity_override >= 0.0f) {
    look.bloom_intensity = set.bloom_intensity_override;
  }
  if (set.exposure_override >= 0.0f) {
    look.exposure = set.exposure_override;
  }
  if (set.gamma_override >= 0.0f) {
    look.gamma = set.gamma_override;
  }
  return look;
}

render_frame_state::render_frame_state(::scene::scene* scn_, float dt_, float t_)
  : scn(scn_)
  , dt(dt_)
  , t(t_)
  , look()
  , picture(NULL)
{
}

void
deferred_render_ctx::begin_screen(render_frame_state& frame)
{
  rend::context_ifc* ctx = rend::context();
  ctx->set_blend(false);
  ctx->set_depth_test(false);
  ctx->set_color_mask(true, true, true, true);
  fb_screen->bind_preserve();

  if (frame.picture != NULL) {
    return;
  }
  // the first pass on the screen picture
  frame.picture = m_tex_render_emission;
  ::scene::camera* cam = ::scene::scene::active_scene->active_camera;
  frame.view = cam->get_view_mat4();
  frame.proj = cam->get_projection_mat4();
  frame.view_proj_inverse = (frame.proj * frame.view).inverse();
  frame.cam_pos = cam->pos();
  frame.cam_dir = cam->dir();
  typedef structs::triple<float*, int, int> uniform;
  frame.uniforms.set("viewMatrix", uniform(&frame.view.e00, 16, 5));
  frame.uniforms.set("projectionMatrix", uniform(&frame.proj.e00, 16, 6));
  frame.uniforms.set("viewProjectionInverse", uniform(&frame.view_proj_inverse.e00, 16, 7));
  frame.uniforms.set("view_cam_pos", uniform(&frame.cam_pos.x, 3, 8));
  frame.uniforms.set("view_cam_dir", uniform(&frame.cam_dir.x, 3, 9));
}

void
deferred_render_ctx::pass_gi_bake(render_frame_state& frame)
{
  ::scene::visual::effects::gi_probe_grid_ctl::process_pending_bakes(frame.scn);
}

// The engine's passes. With each: the pass that has to be before it, the textures
// it uses, and what it draws with.
const deferred_render_ctx::render_pass deferred_render_ctx::s_passes[] = {
#ifdef ENV_HAS_PROFILING
#define PASS(name, timer) #name, &deferred_render_ctx::pass_##name, profiling::timer
#else
#define PASS(name, timer) #name, &deferred_render_ctx::pass_##name, 0
#endif
  { PASS(shadows, DURATION_DRAW_SHADOWS), NULL, { "default_shadow_depthmap" } },
  { PASS(gbuffer, DURATION_DRAW_GBUFFER),
    NULL,
    { "render_albedo", "render_position", "render_normal", "render_emission", "render_depthmap" } },
  { PASS(gi_bake, DURATION_DRAW_GI_BAKE), NULL, {} },
  { PASS(lights, DURATION_DRAW_LIGHTS),
    "gbuffer",
    { "screen_albedo", "screen_albedo2", "default_shadow_depthmap" }, // (shadow_mask* only for soft shadows)
    { "lights", "shadow_mask", "shadow_blur" } },
  { PASS(ssao, DURATION_DRAW_SSAO), "gbuffer", { "screen_albedo", "screen_albedo2" }, { "" } },
  { PASS(bloom, DURATION_DRAW_BLOOM), "gbuffer", { "screen_albedo", "screen_albedo2", "screen_bloom" }, { "" } },
  { PASS(compose, DURATION_DRAW_COMPOSE), "gbuffer", { "screen_albedo", "screen_albedo2" }, { "" } },
  { PASS(antialias, DURATION_DRAW_AA), "compose", { "screen_albedo", "screen_albedo2" }, { "" } },
  { PASS(display, DURATION_DRAW_PRESENT), "compose", { "screen_albedo" }, { "" } },
#undef PASS
};

const deferred_render_ctx::render_pass*
deferred_render_ctx::find_pass(const char* name)
{
  for (_size i = 0; i < sizeof(s_passes) / sizeof(s_passes[0]); ++i) {
    if (strcmp(s_passes[i].name, name) == 0) {
      return &s_passes[i];
    }
  }
  return NULL;
}

structs::hashmap<structs::string, render_pass_ifc*> deferred_render_ctx::s_game_passes;

void
deferred_render_ctx::add_pass(const char* name, render_pass_ifc* pass)
{
  s_game_passes.set(name, pass);
}

render_pass_ifc*
deferred_render_ctx::find_game_pass(const structs::string& name)
{
  render_pass_ifc* const* found = s_game_passes[name];
  return found != NULL ? *found : NULL;
}

static bool
is_shader_file(const structs::string& shader)
{
  static const char ending[] = ".frag";
  const _size length = shader.getLength(), end = sizeof(ending) - 1;
  return length > end && strcmp(shader.cstr() + length - end, ending) == 0;
}

static structs::string
shader_file_path(const structs::string& shader)
{
  return data::try_resolve_asset_full_filename(shader, data::asset_load_args().data_dirs);
}

// The textures and shaders of a pass that only the game has.
static bool
check_game_pass(const render_pipeline& pipeline,
                const render_pipeline::pass& pass,
                bool has_code,
                const structs::string& who,
                structs::string& error)
{
  if (pass.shaders.size() == 0 && !has_code) {
    error = who + " is not one the engine has, so it needs a \"shader\" or code of the game";
    return false;
  }
  // (with code of the game it can have more, by what each is for: the code finds
  // them with pass_shader; one with none is drawn after it)
  if (!has_code && (pass.shaders.size() > 1 || (pass.shaders.size() == 1 && pass.shaders[""] == NULL))) {
    error = who + " is the game's and has no code of the game, such a pass has one \"shader\"";
    return false;
  }
  for (int i = 0; i < pass.reads.size(); ++i) {
    const structs::string& tex = pass.reads.values()[i];
    if (tex != "picture" && !pipeline.has_texture(tex.cstr())) {
      error = who + " reads a texture \"" + tex + "\", there is none";
      return false;
    }
  }
  if (pass.writes.getLength() > 0 && pass.writes != "picture") {
    const render_pipeline::texture* tex = pipeline.find_texture(pass.writes.cstr());
    if (tex == NULL || tex->format == render_pipeline::DEPTH || tex->shadow_size) {
      error = who + " can not write \"" + pass.writes + "\": that has to be a texture of the picture's size, not depth";
      return false;
    }
  } else if (!pipeline.has_texture("screen_albedo") || !pipeline.has_texture("screen_albedo2")) {
    error = who + " needs the textures \"screen_albedo\" and \"screen_albedo2\"";
    return false;
  }
  return true;
}

bool
deferred_render_ctx::check_pipeline(const render_pipeline& pipeline, structs::string& error)
{
  for (int i = 0; i < pipeline.passes.size(); ++i) {
    const render_pipeline::pass& wanted = pipeline.passes[i];
    const structs::string who = structs::string("pass \"") + wanted.name + "\"";
    for (int si = 0; si < wanted.shaders.size(); ++si) {
      const structs::string& shader = wanted.shaders.values()[si];
      if (is_shader_file(shader) ? shader_file_path(shader).is_empty()
                                 : game_instance->assets->shaders[shader] == NULL) {
        error = who + ": there is no shader \"" + shader + "\"";
        return false;
      }
    }
    const render_pass* pass = find_pass(wanted.name.cstr());
    if (pass == NULL) {
      if (!check_game_pass(pipeline, wanted, find_game_pass(wanted.name) != NULL, who, error)) {
        return false;
      }
      continue;
    }
    if (pass->after != NULL) {
      bool found = false;
      for (int j = 0; j < i && !found; ++j) {
        found = pipeline.passes[j].name == pass->after;
      }
      if (!found) {
        error = who + " needs the pass \"" + pass->after + "\" before it";
        return false;
      }
    }
    for (_size ti = 0; ti < sizeof(pass->textures) / sizeof(pass->textures[0]); ++ti) {
      const char* tex = pass->textures[ti];
      if (tex != NULL && !pipeline.has_texture(tex)) {
        error = who + " needs a texture \"" + tex + "\"";
        return false;
      }
    }
    for (_size si = 0; si < sizeof(pass->shaders) / sizeof(pass->shaders[0]); ++si) {
      const char* part = pass->shaders[si];
      if (part != NULL && wanted.shaders[part] == NULL) {
        error = part[0] == '\0' ? who + " needs a \"shader\"" : who + " needs one of its \"shaders\": \"" + part + "\"";
        return false;
      }
    }
  }
  if (!pipeline.has_pass("display")) {
    error = "there is no pass \"display\", nothing would be seen";
    return false;
  }
  return true;
}

gl::shader*
deferred_render_ctx::load_pass_shader(const structs::string& file)
{
  data::memstore* assets = game_instance->assets;
  if (assets->shaders[file] == NULL) { // (a file is stored by its path)
    assets->load_shader_code(file,
                             shader_file_path(file),
                             rend::consts::FRAGMENT_SHADER,
                             false,
                             structs::hashmap<structs::string, structs::string>());
    assets->load_shader_program(
      file, (*assets->shader_codes["__screen_vert"])->get(), (*assets->shader_codes[file])->get());
    assets->load_shader(file, (*assets->shader_programs[file])->get());
  }
  return (*assets->shaders[file])->get();
}

void
deferred_render_ctx::load_pass_shaders()
{
  for (int i = 0; i < m_pipeline.passes.size(); ++i) {
    const render_pipeline::pass& pass = m_pipeline.passes[i];
    for (int si = 0; si < pass.shaders.size(); ++si) {
      m_pass_shaders.set(pass.name + "/" + pass.shaders.keys()[si], load_pass_shader(pass.shaders.values()[si]));
    }
    for (int si = 0; si < pass.settings.size(); ++si) {
      bool found = false;
      for (int pi = 0; pi < pass.shaders.size() && !found; ++pi) {
        gl::shader* shader = pass_shader(pass.name.cstr(), pass.shaders.keys()[pi].cstr());
        found = shader->get_uniform_locat(pass.settings[si].name.cstr()) != cNPOS32;
      }
      if (!found) {
        mLOG(platf::log_type::WARNING,
             "Render pass %s: its shader has no use for the setting %s.",
             pass.name.cstr(),
             pass.settings[si].name.cstr());
      }
    }
  }
}

gl::shader*
deferred_render_ctx::pass_shader(const char* pass, const char* part) const
{
  gl::shader* const* found = m_pass_shaders[structs::string(pass) + "/" + part];
  return found != NULL ? *found : NULL;
}

void
deferred_render_ctx::apply_settings(const render_pipeline::pass& pass, gl::shader* shader)
{
  shader->set_active_program(gl::shader_program::PROGRAM_RENDERPASS);
  shader->active_program()->use();
  for (int i = 0; i < pass.settings.size(); ++i) {
    const render_pipeline::setting& one = pass.settings[i];
    const _size at = shader->get_uniform_locat(one.name.cstr());
    const float* v = one.values;
    switch (one.count) {
      case 0: shader->uniform1i(at, v[0] != 0.0f ? 1 : 0); break;
      case 1: shader->uniform1f(at, v[0]); break;
      case 2: shader->uniform2f(at, v[0], v[1]); break;
      case 3: shader->uniform3f(at, v[0], v[1], v[2]); break;
      default: shader->uniform4f(at, v[0], v[1], v[2], v[3]); break;
    }
  }
}

bool
deferred_render_ctx::set_setting(const char* pass, const char* name, const float* values, int count)
{
  for (int i = 0; i < m_pipeline.passes.size(); ++i) {
    if (m_pipeline.passes[i].name != pass) {
      continue;
    }
    structs::list<render_pipeline::setting>& settings = m_pipeline.passes[i].settings;
    for (int si = 0; si < settings.size(); ++si) {
      if (settings[si].name == name && math::fmax(settings[si].count, 1) == count) {
        for (int vi = 0; vi < count; ++vi) {
          settings[si].values[vi] = values[vi];
        }
        return true;
      }
    }
  }
  return false;
}

struct game_pass_bind
{
  const render_pipeline::pass* pass;
  render_pass_ifc* code;
  int free_unit;
  void (*apply)(const render_pipeline::pass& pass, gl::shader* shader);
};

static void
bind_game_pass(gl::shader* shader, void* data)
{
  const game_pass_bind& what = *(const game_pass_bind*)data;
  what.apply(*what.pass, shader);
  if (what.code != NULL) {
    what.code->bind(shader, what.free_unit);
  }
}

// A pass the engine does not have: the game's code, then its shader over the
// whole picture.
void
deferred_render_ctx::run_game_pass(const render_pipeline::pass& pass, render_frame_state& frame)
{
  render_pass_ifc* code = find_game_pass(pass.name);
  if (code != NULL && !code->run(frame)) {
    return;
  }
  gl::shader* shader = pass_shader(pass.name.cstr());
  if (shader == NULL) {
    return;
  }
  begin_screen(frame);
  structs::hashmap<structs::string, gl::texture*> textures;
  for (int i = 0; i < pass.reads.size(); ++i) {
    const structs::string& tex = pass.reads.values()[i];
    textures.set(pass.reads.keys()[i], tex == "picture" ? frame.picture : find_texture(tex.cstr()));
  }
  if (pass.writes.getLength() > 0 && pass.writes != "picture") {
    fb_screen->set_colormap_texture(find_texture(pass.writes.cstr()), 0, false);
  } else {
    // read one picture, write the other
    frame.picture = get_alt_screen_color_map(frame.picture);
    fb_screen->set_colormap_texture(frame.picture, 0, false);
  }
  game_pass_bind bind = { &pass, code, (int)textures.size(), apply_settings };
  gl::framebuffer::render_quad(shader,
                               textures,
                               math::vec4(0.0f, 0.0f, fb_screen->m_width, fb_screen->m_height),
                               &frame.uniforms,
                               bind_game_pass,
                               &bind);
}

// is the pass switched on (by the settings, or by what the frame has)
bool
deferred_render_ctx::pass_enabled(const char* name, const render_frame_state& frame) const
{
  if (strcmp(name, "gi_bake") == 0) {
    return features().gi_probes;
  }
  if (strcmp(name, "bloom") == 0) {
    return global_settings->rendering.do_bloom;
  }
  if (strcmp(name, "antialias") == 0) {
    return global_settings->rendering.aa_type != settings::render_settings::AA_NONE;
  }
  return true;
}

void
deferred_render_ctx::render_frame(::scene::scene* actscene, float dt_frame, float t_last)
{
  if (actscene == NULL) {
    return;
  }
  ::scene::visual::drawlist::begin_skin_palette_frame();

  render_frame_state frame(actscene, dt_frame, t_last);
  frame.look = active_look();
#ifdef ENV_HAS_PROFILING
  profiling::momentary_values[profiling::DURATION_DRAW_GAME_PASSES] = 0.0f;
#endif
  for (int i = 0; i < m_pipeline.passes.size(); ++i) {
    const render_pipeline::pass& wanted = m_pipeline.passes[i];
    const render_pass* pass = find_pass(wanted.name.cstr());
    if (pass != NULL && !pass_enabled(pass->name, frame)) {
      continue;
    }
#ifdef ENV_HAS_PROFILING
    float duration = 0.0f;
    profiling::time_start(duration);
#endif
    if (pass != NULL) {
      for (int si = 0; si < wanted.shaders.size() && wanted.settings.size() > 0; ++si) {
        apply_settings(wanted, pass_shader(pass->name, wanted.shaders.keys()[si].cstr()));
      }
      (this->*pass->run)(frame);
    } else {
      run_game_pass(wanted, frame);
    }
#ifdef ENV_HAS_PROFILING
    profiling::time_end(duration);
    if (pass != NULL) {
      profiling::momentary_values[pass->timer] = duration;
    } else {
      profiling::momentary_values[profiling::DURATION_DRAW_GAME_PASSES] += duration;
    }
#endif
  }
}

// Initialization

const static gl::texture::tex_params defaultTexparams =
  gl::texture::tex_params(rend::consts::WRAP_REPEAT,
                         rend::consts::WRAP_REPEAT,
                         rend::consts::FILTER_NEAREST,
                         rend::consts::FILTER_NEAREST);

static int s_renderw = 1024;
static int s_renderh = 576;
static int s_shadoww = 1024;
static int s_shadowh = 1024;

static void
resolve_render_dimensions(platf::display* display)
{
  s_renderw = 1024;
  s_renderh = (int)(9.0f / 16.0f * (float)s_renderw);
  s_shadoww = 1024;
  s_shadowh = 1024;

  if (global_settings == NULL) {
    return;
  }

  if (global_settings->rendering.render_internal_scale > 0.0f &&
      display != NULL) {
    s_renderw =
      (int)((float)display->width() *
            global_settings->rendering.render_internal_scale);
    s_renderh =
      (int)((float)display->height() *
            global_settings->rendering.render_internal_scale);
    if (s_renderw < 320) {
      s_renderw = 320;
    }
    if (s_renderh < 180) {
      s_renderh = 180;
    }
  }

  if (global_settings->rendering.shadow_map_size > 0) {
    s_shadoww = global_settings->rendering.shadow_map_size;
    s_shadowh = global_settings->rendering.shadow_map_size;
  }
}

void
deferred_render_ctx::init_resources()
{
  ASSERT(display != NULL);
  resolve_render_dimensions(display);

  init_textures();

  // Init render framebuffer
  init_render_fb();
#ifdef ENV_MODE_DEBUG
  init_pick_fb();
#endif
  // Init shadow framebuffer
  init_shadow_fb();
  // Init screen framebuffer
  init_screen_fb();
  if (m_tex_shadow_mask != NULL && m_tex_shadow_mask_blur != NULL) {
    init_shadow_mask_fb();
  }

  load_pass_shaders();

  // Init lights shader
  init_lights_shader();
  init_shadow_mask_shader();

  // Init SSAO shader
  init_ssao_shader();

  // Init blur shader
  init_blur_shader();

  // Init compose shader
  init_compose_shader();

  // Init anti-alising shaders/
  init_aa_shaders();

  // Init screen shader
  init_screen_shader();

  // Init ui stuff
  init_ui();

// init debug graphics
#ifdef ENV_MODE_DEBUG
  ::scene::visual::debug::init_debug_visuals();
#endif

  for (int i = 0; i < m_pipeline.passes.size(); ++i) {
    render_pass_ifc* code = find_game_pass(m_pipeline.passes[i].name);
    if (code != NULL) {
      code->init(this);
    }
  }

  ::scene::visual::effects::init_effects_visuals();
  if (::scene::scene::active_scene != NULL) {
    ::scene::visual::effects::register_with_scene(::scene::scene::active_scene);
  }
}

gl::texture*
deferred_render_ctx::find_texture(const char* name) const
{
  gl::texture* const* tex = m_textures[name];
  return tex != NULL ? *tex : NULL;
}

void
deferred_render_ctx::set_sky_clouds(gl::texture* wholeSky, gl::texture* view)
{
  m_sky_clouds = wholeSky;
  m_sky_clouds_view = wholeSky != NULL ? view : NULL;
}

static gl::texture*
create_texture(const render_pipeline::texture& desc, const structs::string& key)
{
  const uint32 w = desc.shadow_size ? s_shadoww : s_renderw;
  const uint32 h = desc.shadow_size ? s_shadowh : s_renderh;
  if (desc.format == render_pipeline::DEPTH) {
    return create_depthmap(key, w, h);
  }
  gl::texture::tex_params params = defaultTexparams;
  if (desc.linear) {
    params.minfilter = params.magfilter = rend::consts::FILTER_LINEAR;
  }
  switch (desc.format) {
    case render_pipeline::RGBA16F:
      return new gl::texture(
        key.cstr(), w, h, rend::consts::RGBA, rend::consts::RGBA16F, rend::consts::HALF_FLOAT, params);
    case render_pipeline::RGBA32F:
      return new gl::texture(key.cstr(), w, h, rend::consts::RGBA, rend::consts::RGBA32F, rend::consts::FLOAT, params);
    default:
      return new gl::texture(key.cstr(), w, h, rend::consts::RGBA, rend::consts::RGBA, rend::consts::UNSIGNED_BYTE, params);
  }
}

// The textures of the pipeline. The ones it does not have stay NULL.
void
deferred_render_ctx::init_textures()
{
  for (int i = 0; i < m_pipeline.textures.size(); ++i) {
    const render_pipeline::texture& desc = m_pipeline.textures[i];
    const structs::string key = structs::string("__") + desc.name;
    gl::texture* tex = create_texture(desc, key);
    game_instance->assets->add_texture(key, tex);
    m_textures.set(desc.name, tex);
  }

  m_shadow_default_depth = find_texture("default_shadow_depthmap");
  m_tex_render_albedo = find_texture("render_albedo");
  // world positions need full floats: a half float has 6 cm steps at 64 m
  // from the origin, which reads as bumps on flat ground (SSAO acne, light
  // and decal noise)
  m_tex_render_pos = find_texture("render_position");
  m_tex_render_normal = find_texture("render_normal");
  m_tex_render_emission = find_texture("render_emission");
  m_tex_render_depth = find_texture("render_depthmap");
#ifdef ENV_MODE_DEBUG
  m_tex_render_debug = find_texture("render_debug");
#endif
  m_tex_screen_color = find_texture("screen_albedo");
  m_tex_screen_color2 = find_texture("screen_albedo2");
  m_tex_screen_blurred = find_texture("screen_bloom");
  m_tex_shadow_mask = find_texture("shadow_mask");
  m_tex_shadow_mask_blur = find_texture("shadow_mask_blur");
}

void
deferred_render_ctx::init_shadow_fb()
{
  if (fb_shadow != NULL) {
    return;
  }
  structs::list<gl::texture*> shadowFBColormaps;
  // (the depth texture is the default one, every light puts its own in)
  fb_shadow = new gl::framebuffer(s_shadoww, s_shadowh, shadowFBColormaps, m_shadow_default_depth);

  // Set framebuffer display
  ASSERT(display != NULL);
  fb_shadow->set_display(display);
}

void
deferred_render_ctx::init_render_fb()
{
  if (fb_render != NULL) {
    return;
  }
  structs::list<gl::texture*> renderFBColormaps;
  renderFBColormaps.push_back(m_tex_render_albedo);
  renderFBColormaps.push_back(m_tex_render_pos);
  renderFBColormaps.push_back(m_tex_render_normal);
  renderFBColormaps.push_back(m_tex_render_emission);
#ifdef ENV_MODE_DEBUG
  if (m_tex_render_debug != NULL) {
    renderFBColormaps.push_back(m_tex_render_debug);
  }
#endif
  fb_render = new gl::framebuffer(s_renderw, s_renderh, renderFBColormaps, m_tex_render_depth);

  structs::list<gl::texture*> decalFBColormaps;
  decalFBColormaps.push_back(m_tex_render_albedo);
  fb_decals = new gl::framebuffer(s_renderw, s_renderh, decalFBColormaps, NULL);

  // Set framebuffer display
  ASSERT(display != NULL);
  fb_render->set_display(display);
}

#ifdef ENV_MODE_DEBUG
static void
create_pick_fb_at_size(deferred_render_ctx* ctx, const uint32 pickW, const uint32 pickH)
{
  gl::texture* texPickId = new gl::texture("__pick_id",
                                           pickW,
                                           pickH,
                                           rend::consts::RGBA,
                                           rend::consts::RGBA,
                                           rend::consts::UNSIGNED_BYTE,
                                           defaultTexparams);
  game_instance->assets->add_texture("__pick_id", texPickId);
  ctx->tex_pick_id = texPickId;

  gl::texture* texPickPos = new gl::texture("__pick_position",
                                            pickW,
                                            pickH,
                                            rend::consts::RGBA,
                                            rend::consts::RGBA16F,
                                            rend::consts::HALF_FLOAT,
                                            defaultTexparams);
  game_instance->assets->add_texture("__pick_position", texPickPos);

  gl::texture* texPickNormal = new gl::texture("__pick_normal",
                                               pickW,
                                               pickH,
                                               rend::consts::RGBA,
                                               rend::consts::RGBA16F,
                                               rend::consts::HALF_FLOAT,
                                               defaultTexparams);
  game_instance->assets->add_texture("__pick_normal", texPickNormal);

  gl::texture* texPickEmission = new gl::texture("__pick_emission",
                                                 pickW,
                                                 pickH,
                                                 rend::consts::RGBA,
                                                 rend::consts::RGBA16F,
                                                 rend::consts::HALF_FLOAT,
                                                 defaultTexparams);
  game_instance->assets->add_texture("__pick_emission", texPickEmission);

#ifdef ENV_MODE_DEBUG
  gl::texture* texPickDebug = new gl::texture("__pick_debug",
                                              pickW,
                                              pickH,
                                              rend::consts::RGBA,
                                              rend::consts::RGBA,
                                              rend::consts::UNSIGNED_BYTE,
                                              defaultTexparams);
  game_instance->assets->add_texture("__pick_debug", texPickDebug);
#endif

  gl::texture* texPickDepth = new gl::texture("__pick_depthmap",
                                              pickW,
                                              pickH,
                                              rend::consts::DEPTH_COMPONENT,
                                              rend::consts::DEPTH_COMPONENT,
                                              rend::consts::UNSIGNED_SHORT,
                                              defaultTexparams);
  game_instance->assets->add_texture("__pick_depthmap", texPickDepth);

  structs::list<gl::texture*> pickColormaps;
  pickColormaps.push_back(texPickId);
  pickColormaps.push_back(texPickPos);
  pickColormaps.push_back(texPickNormal);
  pickColormaps.push_back(texPickEmission);
#ifdef ENV_MODE_DEBUG
  pickColormaps.push_back(texPickDebug);
#endif

  ctx->fb_pick = new gl::framebuffer(pickW, pickH, pickColormaps, texPickDepth);
  ASSERT(ctx->display != NULL);
  ctx->fb_pick->set_display(ctx->display);
}

void
deferred_render_ctx::init_pick_fb()
{
  if (fb_render == NULL) {
    return;
  }
  ensure_pick_fb_size(math::fmax(1u, (uint32)fb_render->getWidth()),
                      math::fmax(1u, (uint32)fb_render->getHeight()));
}

void
deferred_render_ctx::ensure_pick_fb_size(uint32 width, uint32 height)
{
  width = math::fmax(1u, width);
  height = math::fmax(1u, height);

  if (fb_pick != NULL && (uint32)fb_pick->getWidth() == width &&
      (uint32)fb_pick->getHeight() == height) {
    return;
  }

  mSAFE_DELETE(fb_pick);
  tex_pick_id = NULL;
  create_pick_fb_at_size(this, width, height);
}
#endif

void
deferred_render_ctx::init_screen_fb()
{
  if (fb_screen != NULL) {
    return;
  }
  structs::list<gl::texture*> screenFBColormaps;
  screenFBColormaps.push_back(m_tex_screen_color);
  fb_screen = new gl::framebuffer(s_renderw, s_renderh, screenFBColormaps, NULL);
}

void
deferred_render_ctx::init_shadow_mask_fb()
{
  if (fb_shadow_mask != NULL) {
    return;
  }
  structs::list<gl::texture*> shadowMaskColormaps;
  shadowMaskColormaps.push_back(m_tex_shadow_mask);
  texturemaps_shadow_mask.set("screen_shadow_mask", m_tex_shadow_mask);

  fb_shadow_mask =
    new gl::framebuffer(s_renderw, s_renderh, shadowMaskColormaps, NULL);
}

void
deferred_render_ctx::init_lights_shader()
{
  if (shader_lights != NULL) {
    return;
  }
  shader_lights = pass_shader("lights", "lights");

  gl::texture* defaultShadowTex =
    data::memstore::get_resource_ref("__default_shadow_depthmap")
      .as_texture();

  // Set shader texture maps
  texturemaps_lights.set("screen_position", m_tex_render_pos);
  texturemaps_lights.set("screen_normal", m_tex_render_normal);
  texturemaps_lights.set("screen_emission", m_tex_render_emission);
  texturemaps_lights.set("screen_depth", m_tex_render_depth);
  if (defaultShadowTex != NULL) {
    texturemaps_lights.set("light_shadowmap", defaultShadowTex);
    texturemaps_lights.set("light_shadowmap_dynamic", defaultShadowTex);
  }
}

void
deferred_render_ctx::init_shadow_mask_shader()
{
  if (shader_shadow_mask != NULL) {
    return;
  }
  shader_shadow_mask = pass_shader("lights", "shadow_mask");
  shader_shadow_blur = pass_shader("lights", "shadow_blur");

  texturemaps_shadow_mask.set("screen_position", m_tex_render_pos);
  texturemaps_shadow_mask.set("screen_normal", m_tex_render_normal);
  texturemaps_shadow_mask.set("screen_depth", m_tex_render_depth);

  texturemaps_shadow_blur.set("screen_position", m_tex_render_pos);
  texturemaps_shadow_blur.set("screen_normal", m_tex_render_normal);
  texturemaps_shadow_blur.set("screen_depth", m_tex_render_depth);
}

void
deferred_render_ctx::init_ssao_shader()
{
  if (shader_ssao != NULL) {
    return;
  }
  shader_ssao = pass_shader("ssao");

  // Set shader texture maps
  texturemaps_ssao.set("screen_position", m_tex_render_pos);
  texturemaps_ssao.set("screen_normal", m_tex_render_normal);
  texturemaps_ssao.set("screen_albedo", m_tex_render_albedo);
  texturemaps_ssao.set("screen_emission", m_tex_render_emission);
  texturemaps_ssao.set("screen_depth", m_tex_render_depth);
}

void
deferred_render_ctx::init_blur_shader()
{
  shader_blur = pass_shader("bloom");

  texturemaps_blur.set("tex", m_tex_screen_color);
}

void
deferred_render_ctx::init_compose_shader()
{
  shader_compose = pass_shader("compose");

  texturemaps_compose.set("screen_albedo", m_tex_render_albedo);
  texturemaps_compose.set("screen_emission", m_tex_render_emission);
  // (a texture the pipeline does not have: another one, the shader does not read it then)
  texturemaps_compose.set("screen_bloom", m_tex_screen_blurred != NULL ? m_tex_screen_blurred : m_tex_render_albedo);
#ifdef ENV_MODE_DEBUG
  if (m_tex_render_debug != NULL) {
    texturemaps_compose.set("screen_debug", m_tex_render_debug);
  }
#endif
  texturemaps_compose.set("screen_depth", m_tex_render_depth);
  texturemaps_compose.set("screen_position", m_tex_render_pos);
  texturemaps_compose.set("screen_normal", m_tex_render_normal); // (water: its w 2)
}

void
deferred_render_ctx::init_aa_shaders()
{
  shader_fxaa = pass_shader("antialias");

  texturemaps_aa.set("screen_color", m_tex_screen_color);
}

void
deferred_render_ctx::init_screen_shader()
{
  shader_screen = pass_shader("display");

  texturemaps_screen.set("screen_color", m_tex_screen_color);
}

void
deferred_render_ctx::init_ui()
{
  // Create ui
  data::stored_resource<gl::shader>** uiShader =
    game_instance->assets->shaders["__ui_shad"];
  ASSERT(uiShader != NULL);
  if (uiShader == NULL)
    return;
  ui = new ::ui::ui((*uiShader)->get(), display);

  // Set main font
  data::stored_resource<gl::texture_font>** mainFont =
    game_instance->assets->texture_fonts["__default_font"];
  ASSERT(mainFont != NULL);
  if (mainFont == NULL)
    return;
  main_font = (*mainFont)->get();
}

void
deferred_render_ctx::uninit()
{
#ifdef ENV_MODE_DEBUG
  ::scene::visual::debug::uninit_debug_visuals();
#endif

  ::scene::visual::effects::uninit_effects_visuals();

  for (int i = 0; i < m_pipeline.passes.size(); ++i) {
    render_pass_ifc* code = find_game_pass(m_pipeline.passes[i].name);
    if (code != NULL) {
      code->uninit();
    }
  }
  m_pass_shaders.clear();

  if (game_instance == NULL || game_instance->assets == NULL) {
    return;
  }
  data::memstore* assets = game_instance->assets;
  for (int i = 0; i < m_pipeline.textures.size(); ++i) {
    assets->release_runtime_texture(structs::string("__") + m_pipeline.textures[i].name);
  }
  m_textures.clear();
#ifdef ENV_MODE_DEBUG
  static const char* kKeys[] = {
    "__pick_id",
    "__pick_position",
    "__pick_normal",
    "__pick_emission",
    "__pick_debug",
    "__pick_depthmap",
  };
  for (_size ki = 0; ki < sizeof(kKeys) / sizeof(kKeys[0]); ++ki) {
    assets->release_runtime_texture(kKeys[ki]);
  }
#endif

  m_shadow_default_depth = NULL;
  m_tex_render_albedo = NULL;
  m_tex_render_pos = NULL;
  m_tex_render_normal = NULL;
  m_tex_render_emission = NULL;
  m_tex_render_depth = NULL;
#ifdef ENV_MODE_DEBUG
  m_tex_render_debug = NULL;
#endif
  m_tex_screen_color = NULL;
  m_tex_screen_color2 = NULL;
  m_tex_screen_blurred = NULL;
  m_tex_shadow_mask = NULL;
  m_tex_shadow_mask_blur = NULL;
}