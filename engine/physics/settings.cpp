#include "./settings.h"

namespace physics {

  physics_settings::physics_settings():
      stepFrequency(60)
    , quatNormalizeSkip(2)
    , quatNormalizeFast(true)
    , gx(0)
    , gy(0)
    , gz(0)
    , iterations(3)
    , maxSubSteps(20)
    , tolerance(0.0001)
    , k(1e6), d(3.0f)
    , paused(false)
    , particleSize(0.1f)
  {}

  physics_settings_alph::physics_settings_alph():
      simulation_paused(false)
    , num_iterations(7)
    , gravity_acc(9.8)
      //from 0 to 1
    , vel_dt_damping(0.98)
      //sleep
    , eps_sleep(0.05)
    , motion_accum_coeff(0.96)
    , min_v(1e-3)
    , min_w(1e-3)
      //contact
    , contact_pos_correction(true)
    , contact_allowed_penetr(0.0001f)
    , contact_bias_factor(0.1f)//0.1 to 0.3
  {}

  physics_settings settings= physics::physics_settings();

}