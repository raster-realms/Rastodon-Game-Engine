#ifndef ENGINE_GAME_H_
#define ENGINE_GAME_H_

#include "../dll.h"
#include "../data.h"
#include "../data/memstore/assets.h"
#include "../physics/clock.h"
#include "../platf.h"
#include "../scene.h"
#include "../settings.h"
#include "./render_context_ifc.h"
#include "./render_api.h"
#include "./render_pipeline.h"
#include "./render_pass.h"
#include "./tasks/tasks.h"


class deferred_render_ctx : public render_context_ifc
{
public:
  // Can the engine do what the file says. False: why not is in `error`.
  static bool check_pipeline(const render_pipeline& pipeline, structs::string& error);

  // The code for a pass of the game: the pipeline files can have a pass with
  // this name then. Before the pipeline is set; the pass stays the caller's.
  static void add_pass(const char* name, render_pass_ifc* pass);

  // of a pipeline that check_pipeline has let through
  explicit deferred_render_ctx(const render_pipeline& pipeline);
  ~deferred_render_ctx() override;

  render_features features() const override;

  void init(platf::display* display) override;
  void uninit() override;

  void render_frame(::scene::scene* scene, float dt, float t) override;

  ::ui::ui* get_ui() override;
  gl::texture_font* get_main_font() override;
  uint32 screen_width() const override;
  uint32 screen_height() const override;

  // a texture of the pipeline, NULL: it has none with that name
  gl::texture* find_texture(const char* name) const;
  // Another value for a setting of a pass, see render_pipeline::setting. False:
  // the pipeline file has no such setting there.
  bool set_setting(const char* pass, const char* name, const float* values, int count);

  // For passes: the picture is bound for drawing over the whole of it, without
  // blending and depth.
  void begin_screen(render_frame_state& frame);
  // What a pass draws with, by what it is for. NULL: the pipeline has no such
  // pass.
  gl::shader* pass_shader(const char* pass, const char* part = "") const;
  // Clouds for the sky that compose draws, from a pass of the game: the whole sky
  // (u round Z, v up from the horizon) and the view, each rgb: light they add, a:
  // how much shows through (see sky_map.slang). view NULL: the whole sky is
  // used. For the frame they are given in; none: no clouds.
  void set_sky_clouds(gl::texture* wholeSky, gl::texture* view);

private:
  // One step of a frame, known by its name. Each is in game/passes.
  struct render_pass
  {
    const char* name;
    void (deferred_render_ctx::*run)(render_frame_state& frame);
    int timer; // profiling::timer_ids
    const char* after; // the pass that has to be before it, or NULL
    const char* textures[5]; // the ones it can not do without
    const char* shaders[3];  // the same, by what each is for
  };
  static const render_pass s_passes[];
  static const render_pass* find_pass(const char* name);
  static structs::hashmap<structs::string, render_pass_ifc*> s_game_passes;
  static render_pass_ifc* find_game_pass(const structs::string& name);
  bool pass_enabled(const char* name, const render_frame_state& frame) const;

  void pass_shadows(render_frame_state& frame);
  void pass_gbuffer(render_frame_state& frame);
  void pass_gi_bake(render_frame_state& frame);
  void pass_lights(render_frame_state& frame);
  void pass_ssao(render_frame_state& frame);
  void pass_bloom(render_frame_state& frame);
  void pass_compose(render_frame_state& frame);
  void pass_antialias(render_frame_state& frame);
  void pass_display(render_frame_state& frame);
  void run_game_pass(const render_pipeline::pass& pass, render_frame_state& frame);

  static gl::shader* load_pass_shader(const structs::string& file);
  void load_pass_shaders();
  static void apply_settings(const render_pipeline::pass& pass, gl::shader* shader);
  render_look active_look() const;
  void apply_camera_cull_mode(::scene::scene* scene);
  void render_gbuffer(::scene::scene* scene, float dt, float t);
  void render_deferred_decals(::scene::scene* scene, float dt, float t);

  // Initialization
  void init_resources();
  void init_textures();

public:

  // Initialization (resource setup)
  void init_shadow_fb();
  void init_render_fb();
  void init_screen_fb();
  void init_shadow_mask_fb();

  void init_lights_shader();
  void init_shadow_mask_shader();
  void init_ssao_shader();
  void init_blur_shader();
  void init_compose_shader();
  void init_aa_shaders();
  void init_screen_shader();

  void init_ui();

  // Frame buffers

  // Light shadow maps computation.
  gl::framebuffer* fb_shadow;

  // Scene rendering.
  gl::framebuffer* fb_render;
  gl::framebuffer* fb_decals;

#ifdef ENV_MODE_DEBUG
  gl::framebuffer* fb_pick;
  gl::texture* tex_pick_id = NULL;
  void init_pick_fb();
  void ensure_pick_fb_size(uint32 width, uint32 height);
#endif

  // Screenspace rendering.
  gl::framebuffer* fb_screen;
  gl::framebuffer* fb_shadow_mask;

  // Shaders

  // 0) optional shadow passes for lights.

  // 1) render pass (...) => (Albedo, Pos, Normal, Emission, Debug, Screen
  // depth)

  // 2) decals pass (Albedo, Pos, Normal, Screen depth) => (Albedo)
  // (drawn by the scene's decal materials)

  // 3) lights pass (Albedo, Pos, Normal, Emission, Screen depth) => (Emission)
  gl::shader* shader_lights;
  structs::hashmap<structs::string, gl::texture*> texturemaps_lights;

  gl::shader* shader_shadow_mask;
  structs::hashmap<structs::string, gl::texture*> texturemaps_shadow_mask;
  gl::shader* shader_shadow_blur;
  structs::hashmap<structs::string, gl::texture*> texturemaps_shadow_blur;

  // 4) screen space ambient occlusion SSAO (Pos, Normal, Emission, Screen
  // depth) => (Occlusion map)
  gl::shader* shader_ssao;
  structs::hashmap<structs::string, gl::texture*> texturemaps_ssao;

  // 5), 6) screen space blur passees x, y (Emission, Occlusion) => (Emission,
  // Occlusion)
  gl::shader* shader_blur;
  structs::hashmap<structs::string, gl::texture*> texturemaps_blur;

  // 7) compose shader
  // (Albedo, Emission, Occlusion, Debug, Screen depth) => (Screenimage)
  gl::shader* shader_compose;
  structs::hashmap<structs::string, gl::texture*> texturemaps_compose;

  // 8) anti-alising
  gl::shader* shader_fxaa;
  structs::hashmap<structs::string, gl::texture*> texturemaps_aa;

  // 9) screen shader
  gl::shader* shader_screen;
  structs::hashmap<structs::string, gl::texture*> texturemaps_screen;
  bool present_to_display;

  // ui
  ::ui::ui* ui;
  gl::texture_font* main_font;

  platf::display* display;

  uint32 width_screen, height_screen;

private:
  inline gl::texture* get_alt_screen_color_map(gl::texture* tex)
  {
    if (tex == m_tex_screen_color) {
      return m_tex_screen_color2;
    } else {
      return m_tex_screen_color;
    }
  }

  gl::texture* m_sky_clouds = NULL; // see set_sky_clouds
  gl::texture* m_sky_clouds_view = NULL;
  render_pipeline m_pipeline;
  structs::hashmap<structs::string, gl::texture*> m_textures; // by its name in the pipeline
  structs::hashmap<structs::string, gl::shader*> m_pass_shaders; // by pass and part: "lights/shadow_mask"

  // Shadow pass texture references
  gl::texture* m_shadow_default_depth = NULL;
  // Render texture references
  gl::texture* m_tex_render_albedo = NULL;
  gl::texture* m_tex_render_pos = NULL;
  gl::texture* m_tex_render_normal = NULL;
  gl::texture* m_tex_render_emission = NULL;
  gl::texture* m_tex_render_depth = NULL;
#ifdef ENV_MODE_DEBUG
  gl::texture* m_tex_render_debug = NULL;
#endif
  // Screen texture refs
  gl::texture* m_tex_screen_color = NULL;
  gl::texture* m_tex_screen_color2 = NULL;
  gl::texture* m_tex_screen_blurred = NULL;
  gl::texture* m_tex_shadow_mask = NULL;
  gl::texture* m_tex_shadow_mask_blur = NULL;
};

class game : public platf::display_hndl
{
public:
  game();
  virtual ~game();

  virtual bool init();
  virtual bool update();
  virtual bool uninit();

  render_context_ifc* graphics;
  data::memstore* assets;

  // How the picture is made: a file in the data folder, see render_pipeline.h.
  // Before init it is only noted; later the renderer changes to it at once.
  // False: the file is not good (the log says why), the one before stays.
  bool set_pipeline(const structs::string& file);
  inline const structs::string& pipeline() const { return m_pipeline_file; }

  bool scene_load(::scene::scene* sceneobj);
  bool scene_unload();

  // task runner
  tasks::task_runner taskexec;

  /*virtual void* construct_obj(const structs::string& classname,
                               const data::game_class_constr_args&
     constrargs);*/

protected:
  // Once a frame, before the scene is updated, not while the game is paused.
  // What the game does is its own business (menus, loading, levels, ...).
  // False: something went wrong, the game stops.
  virtual bool update_game() = 0;
  virtual bool update_ui_state() = 0;

  virtual bool on_game_init();
  virtual bool on_game_uninit();

  void scene_update();

  structs::string m_pipeline_file;
};

// application context
extern ENGINE_DATA game* game_instance;

#endif