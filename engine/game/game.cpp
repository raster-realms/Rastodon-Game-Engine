#include "./game.h"
#include "./render_api.h"
#include "./og/og_helpers.h"

#include "../data.h"
#include "../engine.h"
#include "../platf/packed_files.h"
#include "../scene.h"
#include "../settings.h"
#include <engine/rend/shader_metadata.h>


game* game_instance = NULL;

game::game()
  : platf::display_hndl()
  , graphics(NULL)
  , assets(NULL)
  , m_pipeline_file("pipelines/deferred.json")
{
}

game::~game()
{
  mSAFE_DELETE(graphics);
}

// void game::on_drawable_registered(::scene::visual::drawable* drawable) {}

bool
game::init()
{

  // check active display
  if (display == NULL) {
    ASSERT(false);
    return false;
  }

  // bootstrap point
  if (!on_game_init()) {
    ASSERT(false);
    return false;
  }

  if (!set_pipeline(m_pipeline_file)) {
    return false; // (the log says what is wrong with the file)
  }


  return true;
}

bool
game::set_pipeline(const structs::string& file)
{
  if (graphics != NULL && m_pipeline_file == file) {
    return true;
  }
  if (display == NULL) {
    m_pipeline_file = file;
    return true;
  }

  render_pipeline wanted;
  structs::string error;
  if (!wanted.load(global_settings->data_dir + file, error) || !deferred_render_ctx::check_pipeline(wanted, error)) {
    mLOG(platf::FATAL, "Render pipeline %s: %s.", file.cstr(), error.cstr());
    return false;
  }

  if (graphics != NULL) {
    graphics->uninit();
    mSAFE_DELETE(graphics);
  }

  m_pipeline_file = file;
  graphics = new deferred_render_ctx(wanted);
  graphics->init(display);

  return true;
}

bool
game::uninit()
{
  if (!on_game_uninit()) {
    ASSERT(false);
    return false;
  }

  // a scene that belongs to an asset bin goes with the bin
  if (::scene::scene::active_scene != NULL &&
      ::scene::scene::active_scene->binref == NULL) {
    mSAFE_DELETE(::scene::scene::active_scene);
  }
  ::scene::scene::active_scene = NULL;


  if (graphics != NULL) {
    graphics->uninit();
  }

  if (assets != NULL) {
    assets->clear();
  }

  mSAFE_DELETE(graphics);

  return true;
}

bool
game::on_game_init()
{
  platf::set_packed_files_dir(global_settings->data_dir.cstr());
  rend::set_shader_data_dir(global_settings->data_dir.cstr());

  // Load engine bootstrap files
  if (!data::load_assets_file(global_settings->data_dir +
                              "engine_bootstrap_assets.json")) {
    mLOG(platf::FATAL,
         "Failed to load assets from \"engine_bootstrap_assets.json\".");
    ASSERT(false);
    return false;
  }

  return true;
}

bool
game::on_game_uninit()
{
  return true;
}

bool
game::update()
{
  const double& DT_dyn = global_settings->cpu_frame_dt; // 1.0/70.0;//s
  const double& DT_max = global_settings->max_frame_dt; // s

  static double t_curr = platf::get_ticks() / 1e3;
  static double accumulator = 0.0;

  physics::clock& glbclk = physics::clock::global;

  // begin frame
  display->begin_frame();
  display->clear(0.01f, 0.01f, 0.01f, 1.0f);

  // handle input events
  // if(!m_settings.gamePaused)
  //{
  display->update();
  //}

  double t_new = platf::get_ticks() / 1e3;
  double dt_frame = t_new - t_curr;
  double t_last = t_curr;

  // limit max render frame; the time over it (a long frame: loading, a
  // hitch) is dropped, not caught up later by running the game fast
  if (dt_frame > DT_max) {
    dt_frame = DT_max;
    t_curr = t_new - DT_max;
    t_last = t_curr;
  }

  ::scene::scene*& actscene = ::scene::scene::active_scene;



  if (global_settings != NULL &&
      global_settings->loop_hooks.before_frame != NULL) {
    global_settings->loop_hooks.before_frame((float)dt_frame);
  }

  glbclk.dt_frame = dt_frame;
  if (!global_settings->game_paused) {
    if (::scene::scene::active_scene != NULL) {
      ::scene::scene::active_scene->move_followers((float)dt_frame);
    }
    if (!update_game()) {
      ASSERT(false);
      return false;
    }

    // integrate game dynamics
    accumulator += dt_frame;
    glbclk.i_itt = 0;
    glbclk.n_itt = (_size)(accumulator / DT_dyn);

    // ASSERT(accumulator>= DT_dyn);
    while (accumulator >= DT_dyn) {
      glbclk.dt = DT_dyn;
      glbclk.t_last = glbclk.t;
      t_curr += DT_dyn;
      glbclk.t = t_curr;

      scene_update();

      accumulator -= DT_dyn;
      glbclk.i_itt++;
    }

    // interpolate dynamics to frame end
    {
      double alpha = accumulator / DT_dyn;

      /*
      const double alpha = accumulator ∕ dt;
      State state = currentState * alpha +
      previousState * ( 1.0 - alpha );
      render( state );
      */

      // add to global clock t
      /*t_curr+= accumulator;
      glbclk.t= t_curr;
      ASSERT(math::fabsf(t_curr- t_new) < cEPS_E5);

      //zero the accumulator variable
      accumulator= 0.0;
    */
    }
  } else {
    accumulator = 0.0;
    glbclk.t_last = t_curr;
    glbclk.t = t_new;
    t_curr = t_new;

    glbclk.i_itt = 0;
    glbclk.n_itt = 0;

    // scene static update
    ::scene::scene* actscene_ = ::scene::scene::active_scene;
    if (actscene_ != NULL) {
      actscene_->paused_update();
    }
  }

  if (glbclk.n_itt == 0 && global_settings != NULL &&
      !global_settings->game_paused) {
    if (global_settings->loop_hooks.before_scene_update != NULL) {
      global_settings->loop_hooks.before_scene_update((float)dt_frame);
    }
    if (global_settings->loop_hooks.after_scene_update != NULL) {
      global_settings->loop_hooks.after_scene_update((float)dt_frame);
    }
  }

#ifdef ENV_HAS_PROFILING
  profiling::time_start(profiling::momentary_values[profiling::DURATION_DRAW]);
  profiling::time_start(profiling::momentary_values[profiling::DURATION_DRAW_PREP]);
#endif

  if (global_settings != NULL &&
      global_settings->loop_hooks.before_render != NULL) {
    global_settings->loop_hooks.before_render((float)dt_frame);
  }


#ifdef ENV_HAS_PROFILING
  profiling::time_end(profiling::momentary_values[profiling::DURATION_DRAW_PREP]);
  profiling::time_start(profiling::momentary_values[profiling::DURATION_DRAW_RENDER]);
#endif

  if (actscene != NULL && (global_settings == NULL ||
                           !global_settings->rendering.skip_scene_render)) {
    graphics->render_frame(actscene, (float)dt_frame, (float)t_last);
  }

  if (global_settings != NULL &&
      global_settings->loop_hooks.after_render != NULL) {
    global_settings->loop_hooks.after_render((float)dt_frame);
  }

#ifdef ENV_HAS_PROFILING
  profiling::time_end(profiling::momentary_values[profiling::DURATION_DRAW_RENDER]);
  profiling::time_start(profiling::momentary_values[profiling::DURATION_DRAW_UI]);
#endif

  {
    ::ui::ui* ui = graphics->get_ui();
    if (ui != NULL) {
      ui->drawBegin();
      gl::texture_font* main_font = graphics->get_main_font();
      if (main_font != NULL) {
        ui->bindFont(main_font);
      }
      ui->resetStyle();

      if (global_settings->rendering.render_game_ui) {
#ifdef ENV_HAS_PROFILING
        profiling::time_start(
          profiling::momentary_values[profiling::DURATION_DRAW_UI_GAME]);
#endif
        if (!update_ui_state()) {
          ASSERT(false);
          return false;
        }
#ifdef ENV_HAS_PROFILING
        profiling::time_end(
          profiling::momentary_values[profiling::DURATION_DRAW_UI_GAME]);
#endif
      }


      ui->drawEnd();
    }
  }

#ifdef ENV_HAS_PROFILING
  profiling::time_end(profiling::momentary_values[profiling::DURATION_DRAW_UI]);
  profiling::time_end(profiling::momentary_values[profiling::DURATION_DRAW]);
#endif

  if (global_settings != NULL &&
      global_settings->loop_hooks.after_frame != NULL) {
    global_settings->loop_hooks.after_frame((float)dt_frame);
  }

#ifdef ENV_MODE_DEBUG
  // the frame's debug shapes are drawn: cleared now, not when the next frame
  // starts, so what is drawn between two frames is in the next one
  ::scene::visual::debug::end_frame();
#endif

  // run tasks
  taskexec.process_tasks_by_count(10);

#ifdef ENV_HAS_PROFILING
  profiling::time_end(profiling::momentary_values[profiling::DURATION_CPUFULL]);
#endif


  // close frame
  display->end_frame();

  // Reset the memstore usage counters.
  assets->update_resource_usage();

#ifdef ENV_HAS_PROFILING
  profiling::compute_mean_values(); // finally, before new cpu frame,
                                    // calculate mean values
  profiling::end_frame();
  profiling::time_start(
    profiling::momentary_values[profiling::DURATION_CPUFULL]);
#endif

  // post render & return new game state
  if (actscene != NULL) {
    if (!global_settings->game_paused) {
      // post draw update
      actscene->post_draw(dt_frame, t_last);
    }

    // trigger active scene uninit
    if (actscene->state != ::scene::scene::STATE_DEACTIVATED &&
        display->isClosed()) {
      actscene->uninit();
    }
    if (actscene->state == ::scene::scene::STATE_DEACTIVATED) {
      return false;
    }
  } else {
    if (display->isClosed())
      return false;
  }

  return true;
}

// scenes
bool
game::scene_load(::scene::scene* sceneobj)
{
  ASSERT(sceneobj != NULL);
  ::scene::scene*& actscene = ::scene::scene::active_scene;
  actscene = sceneobj;

  actscene->set_display(display);

  // camera setup
  if (actscene->cameras.size() == 0) {
    actscene->cameras.push_back(new ::scene::camera());
  }
  actscene->active_camera = actscene->cameras[0];
  actscene->active_camera->aspect = display->width() / (float)display->height();

  ASSERT(actscene->state == ::scene::scene::STATE_NULL);
  if (actscene != NULL && actscene->state == ::scene::scene::STATE_NULL) {
    actscene->init();
  }

  return true;
}

bool
game::scene_unload()
{
  ::scene::scene*& actscene = ::scene::scene::active_scene;
  if (actscene != NULL && actscene->state != ::scene::scene::STATE_DEACTIVATED) {
    actscene->uninit();
    actscene = NULL;
  }
  return true;
}

void
game::scene_update()
{
  ::scene::scene* actscene = ::scene::scene::active_scene;
  if (actscene == NULL)
    return;

  // init scene
  if (actscene->state == ::scene::scene::STATE_NULL) {
    // set scene display
    if (actscene->display == NULL) {
      actscene->set_display(display);
    }
    actscene->init();
  }

  const physics::clock& clk = physics::clock::global;

  // pre update
  actscene->pre_update(clk.dt, clk.t);
  if (global_settings != NULL) {
    if (global_settings->loop_hooks.before_scene_update != NULL) {
      global_settings->loop_hooks.before_scene_update((float)clk.dt);
    }
  }
  // update
  actscene->update(clk.dt, clk.t);
  if (global_settings != NULL) {
    if (global_settings->loop_hooks.after_scene_update != NULL) {
      global_settings->loop_hooks.after_scene_update((float)clk.dt);
    }
  }
  // post update
  actscene->post_update(clk.dt, clk.t);
}
