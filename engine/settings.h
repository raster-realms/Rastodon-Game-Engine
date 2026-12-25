#ifndef ENGINE_SETTINGS_H_
#define ENGINE_SETTINGS_H_

#include "./dll.h"

#include "./structs/string.h"

namespace data {
class memstore;
}

namespace scene {
namespace visual {
class material;
}
}

class settings
{
public:
  class render_settings
  {
  public:
    enum antialising_type
    {
      AA_NONE,
      AA_FXAA,
    };

    bool do_SSAO = true;
    float ssao_radius = 1.5f; // world-space AO radius, m (a GI probe grid overrides it)
    // gl::texture* with an equirectangular sky (u = azimuth around Z, v = 0 at
    // the zenith), drawn wherever no geometry was rendered; NULL = flat colour
    void* sky_texture = NULL;
    // a procedural sky drawn instead (sky_procedural): a gradient from the
    // horizon's colour up to the zenith's, brighter round the sun, the sun's
    // disk (and clouds, when a pass of the game gives them, see
    // deferred_render_ctx::set_sky_clouds). Colours as displayed (0..1); sky_sun_dir points at
    // the sun (world, Z up). The compose pass reflects it, and what the
    // screen shows, in water (the normal buffer's w 2).
    bool sky_procedural = false;
    float sky_zenith[3] = { 0.16f, 0.36f, 0.74f };
    float sky_horizon[3] = { 0.7f, 0.8f, 0.9f };
    float sky_sun[3] = { 1.0f, 0.96f, 0.88f };
    float sky_sun_dir[3] = { 0.3f, 0.2f, 0.93f };
    // the map's water (water_plane): one plane at water_level (m) filling
    // every low place, drawn by the compose pass where a view ray crosses it
    // before what the screen shows: what is under it tinted to water_colour
    // and blurred by the way under water (half gone in water_clarity m), its
    // surface mirroring the sky and the scene
    bool water_plane = false;
    float water_level = 0.0f;
    float water_colour[3] = { 0.06f, 0.20f, 0.22f };
    float water_clarity = 2.5f;
    bool do_bloom = true;
    bool do_shadow_blur = false;
    bool shadow_back_face_cull = false;
    bool do_light_culling = false;
    bool do_gi_probes = true;
    int gbuffer_supersample_count = 1;
    float render_internal_scale = 0.0f;
    // an old console's picture: the screen in big pixels, this many across and
    // down (0: off), across this share of the screen's width (a 4:3 picture
    // on a wide screen: black bars at the sides); screen.frag
    int retro_size[2] = { 0, 0 };
    float retro_fill = 1.0f;
    // and its meshes: their corners jump from big pixel to big pixel, their
    // pictures bend (mesh_vertex.slang)
    bool retro_meshes = false;
    // the finished picture's colour tone, each as it is at its default; the
    // UI drawn over it keeps its own colours (screen.frag)
    struct picture_tone
    {
      float brightness = 1.0f, contrast = 1.0f, saturation = 1.0f;
      float warmth = 0.0f;   // -1 blue .. 1 orange
      float tint = 0.0f;     // -1 green .. 1 magenta
      float blacks = 0.0f;   // how far the black is raised to grey
      float vignette = 0.0f; // how much darker the corners are
      float levels = 0.0f;   // the steps a colour has, dithered (below 2: all)
      float shadows[3] = { 0.0f, 0.0f, 0.0f }; // a colour added where it is dark
      float lights[3] = { 0.0f, 0.0f, 0.0f };  // and where it is light
    };
    picture_tone tone;
    // the finished picture blurred, 0 (sharp) to 1; the UI over it stays sharp
    float picture_blur = 0.0f;
    // with it: what is nearer to the camera than this (m) stays sharp and
    // bright (0: nothing), the rest is darkened by this much (0..1)
    float picture_front = 0.0f;
    float picture_dark = 0.0f;
    // the part of the window the finished picture is drawn in, as shares of it:
    // left, top, width, height (a game with several views draws each in its
    // own; the camera's aspect is to be the part's)
    float picture_part[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
    int shadow_map_size = 0;
    antialising_type aa_type = antialising_type::AA_FXAA;

    bool render_fullscreen = false;
    bool render_game_ui = true;
    bool skip_scene_render = false;
    bool draw_debug_geometry = true;
    bool draw_light_debug = true;

    // Negative means default.
    float ambient_light_override = -1.0f;
    float lambert_scale_override = -1.0f;
    float exposure_override = -1.0f;
    float bloom_intensity_override = -1.0f;
    float gamma_override = -1.0f;
  };

  settings();

  bool game_paused;
  structs::string data_dir;
  // the game's own asset file that is loaded at start (may be empty)
  structs::string bootstrap_assets;
  double cpu_frame_dt;
  double max_frame_dt;

  typedef void (*loop_hook_fn)(float dt);
  typedef void (*process_sdl_event_fn)(const void* event);
  struct loop_hooks
  {
    loop_hook_fn before_frame;
    loop_hook_fn before_scene_update;
    loop_hook_fn after_scene_update;
    loop_hook_fn before_render;
    loop_hook_fn after_render;
    loop_hook_fn after_frame;
  };
  loop_hooks loop_hooks;
  process_sdl_event_fn process_sdl_event;

  render_settings rendering;
};

extern ENGINE_DATA settings* global_settings;

class profiling
{
public:
  enum timer_ids
  {
    DURATION_CPUFULL = 0,
    DURATION_COLLISIONS = 1,
    DURATION_PHYSICS = 2,
    DURATION_PRELOGIC = 3,
    DURATION_POSTLOGIC = 4,
    DURATION_DRAW = 5,
    DURATION_POSTDRAW = 6,
    DURATION_EDITOR = 7,
    DURATION_DRAW_PREP = 8,
    DURATION_DRAW_RENDER = 9,
    DURATION_DRAW_SHADOWS = 10,
    DURATION_DRAW_GBUFFER = 11,
    DURATION_DRAW_GAME_PASSES = 12,
    DURATION_DRAW_PRESENT = 14,
    DURATION_DRAW_UI = 15,
    DURATION_DRAW_GI_BAKE = 16,
    DURATION_DRAW_LIGHTS = 17,
    DURATION_DRAW_SSAO = 18,
    DURATION_DRAW_BLOOM = 19,
    DURATION_DRAW_COMPOSE = 20,
    DURATION_DRAW_AA = 21,
    DURATION_DRAW_GBUFFER_SCENE = 22,
    DURATION_DRAW_GBUFFER_DEBUG = 23,
    DURATION_DRAW_SHADOW_BAKE = 24,
    DURATION_DRAW_PREP_EDITOR = 25,
    DURATION_DRAW_PREP_SCENE = 26,
    DURATION_DRAW_UI_GAME = 27,
    DURATION_DRAW_UI_EDITOR = 28,

    TIMERS_SIZE = 29
  };

#ifdef ENV_HAS_PROFILING
  // it measures nothing until start(), and again after stop()
  static void start();
  static void stop();

  static void time_start(float& timevar);
  static void time_end(float& timevar);
  // ends a time started with time_start, and adds it to the frame's timer
  // (for what runs more than once a frame, like the fixed steps)
  static void time_add(float& timevar, timer_ids timer);
  // the frame's timers copied to last_frame_values, and cleared for the next
  static void end_frame();

  static void compute_mean_values();
#else
  // a build without the timing: the calls compile to nothing
  static inline void start() {}
  static inline void stop() {}
  static inline void time_start(float&) {}
  static inline void time_end(float&) {}
  static inline void time_add(float&, timer_ids) {}
  static inline void end_frame() {}
  static inline void compute_mean_values() {}
#endif

  static ENGINE_DATA bool enabled;

  static ENGINE_DATA float momentary_values[timer_ids::TIMERS_SIZE];
  static ENGINE_DATA float mean_values[timer_ids::TIMERS_SIZE];
  // the last whole frame's times, in seconds
  static ENGINE_DATA float last_frame_values[timer_ids::TIMERS_SIZE];
  // frames ended since profiling was switched on: the first one is only part
  // of a frame, so last_frame_values is whole from 2 on
  static ENGINE_DATA int frames_measured;
};

#endif