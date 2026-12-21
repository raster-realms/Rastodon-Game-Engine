#include "./clock.h"

namespace physics
{
  clock clock::global= clock();

  clock::clock():
      dt(1e-4)
    , t(0.0f)
    , t_last(0.0f)
    , i_itt(0)
    , n_itt(0)
  {}
  clock::clock(const physics::clock& clk):
      dt(clk.dt)
    , t(clk.t)
    , t_last(clk.t_last)
    , i_itt(clk.i_itt)
    , n_itt(clk.n_itt)
  {}
}