#include "./settings.h"
#include "./data.h"
#include "./platf.h"

#include "./math.h"

settings::settings()
  : game_paused(false)
  , cpu_frame_dt(1.0 / 70.0)
  , max_frame_dt(0.25)
{
  loop_hooks.before_frame = NULL;
  loop_hooks.before_scene_update = NULL;
  loop_hooks.after_scene_update = NULL;
  loop_hooks.before_render = NULL;
  loop_hooks.after_render = NULL;
  loop_hooks.after_frame = NULL;
  process_sdl_event = NULL;
}

settings* global_settings = NULL;

// profiling

bool profiling::enabled = false;

float profiling::momentary_values[timer_ids::TIMERS_SIZE] = {};
float profiling::mean_values[timer_ids::TIMERS_SIZE] = { 1.0f };
float profiling::last_frame_values[timer_ids::TIMERS_SIZE] = {};
int profiling::frames_measured = 0;

#ifdef ENV_HAS_PROFILING

#define CUTE_TIME_IMPLEMENTATION
#include "./3rdparty/cute_headers/cute_time.h"

void
profiling::start()
{
  if (!enabled) {
    enabled = true;
    frames_measured = 0;
  }
}

void
profiling::stop()
{
  enabled = false;
}

void
profiling::time_start(float& timevar)
{
  if (!enabled) {
    return;
  }
  timevar = ct_now();
}
void
profiling::time_end(float& timevar)
{
  if (!enabled) {
    return;
  }
  timevar = ct_now() - timevar;
}

void
profiling::time_add(float& timevar, timer_ids timer)
{
  if (!enabled) {
    return;
  }
  momentary_values[timer] += ct_now() - timevar;
}

void
profiling::end_frame()
{
  if (!enabled) {
    return;
  }
  for (int i = 0; i < TIMERS_SIZE; ++i) {
    last_frame_values[i] = momentary_values[i];
    momentary_values[i] = 0.0f;
  }
  ++frames_measured;
}

void
profiling::compute_mean_values()
{
  if (!enabled) {
    return;
  }
  static float accum_values[profiling::TIMERS_SIZE][90];
  static _size i_ = 0, size__ = 0;

  float* mean_values = profiling::mean_values;
  float* _values = profiling::momentary_values;

  const _size cap_ = 90;

  for (int k_ = 0; k_ < profiling::TIMERS_SIZE; k_++) {
    accum_values[k_][i_] = _values[k_];
  }

  size__ = math::fmin(size__ + 1, (_size)cap_);
  i_ = (i_ + 1) % cap_;
  if (size__ >= cap_) {
    for (int j_ = 0; j_ < profiling::TIMERS_SIZE; j_++) {
      mean_values[j_] = 0.0;
      for (int s_ = 0; s_ < cap_; s_++)
        mean_values[j_] += accum_values[j_][s_];
      mean_values[j_] /= (float)cap_;
    }
  }
}

#endif
