#ifndef ENGINE_PHYSICS_SETTINGS_H_
#define ENGINE_PHYSICS_SETTINGS_H_

#include "../dll.h"
#include "../ext.h"

namespace physics {

  class physics_settings
  {
  public:
    physics_settings();

    _size stepFrequency;
    _size quatNormalizeSkip;
    bool quatNormalizeFast;
    float gx, gy, gz;

    _size iterations;
    _size maxSubSteps;
    float tolerance;
    float k, d;
    float particleSize;

    bool paused;

    //scene: 0,
    //rendermode: "solid",
    //constraints: false,
    //contacts: false,  // Contact points
    //cm2contact: false, // center of mass to contact points
    //normals: false, // contact normals
    //axes: false, // "local" frame axes

    //shadows: false,
    //aabbs: false,
    //profiling: false,
  };

  class physics_settings_alph {
  public:
    physics_settings_alph();
    uint32 num_iterations;
    float eps_sleep;
    float gravity_acc;
    float vel_dt_damping;
    float motion_accum_coeff;
    //sleep
    float min_v;//min linear velocity
    float min_w;//min angular velocity

    bool contact_pos_correction;
    float contact_allowed_penetr;
    float contact_bias_factor;//0.1 to 0.3

    bool simulation_paused;
  };

  extern ENGINE_DATA physics_settings settings;

}
#endif