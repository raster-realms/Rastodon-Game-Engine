#ifndef ENGINE_PHYSICS_CLOCK_H_
#define ENGINE_PHYSICS_CLOCK_H_

#include "../dll.h"
#include "../ext.h"

namespace physics {

  class clock
  {
  public:
    static ENGINE_DATA clock global;

    clock();
    clock(const physics::clock& clk);

    inline bool is_first_itt() const { return i_itt == 0; }
    inline bool is_last_itt() const { return i_itt == n_itt-1; }

    double dt;//time step
    double dt_frame = 0.0;//time of the frame, at most settings' max_frame_dt
    double t;//local time
    double t_last;//last local time

    _size i_itt, n_itt;
  };
}
#endif