// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_SOLVERS_GAUSS_SEIDEL_SOLVER_H_
#define ENGINE_PHYSICS_SOLVERS_GAUSS_SEIDEL_SOLVER_H_

#include "./solver.h"

namespace physics {

  //Constraint equation Gauss-Seidel solver.
  class gs_solver: public solver
  {
  public:
    gs_solver();

    virtual _size solve(const float dt, physics::world* world);
  };

}

#endif