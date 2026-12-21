// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_SOLVERS_SOLVER_H_
#define ENGINE_PHYSICS_SOLVERS_SOLVER_H_

#include "../../math.h"
#include "../../platf.h"

#include "../equations/equation.h"

namespace physics {

  class world;

  //Constraint equation solver base class
  class solver
  {
  public:
    solver(const _size aitt= 10, const float atoler= 1e-7);

    virtual _size solve(const float dt, physics::world* world);

    inline _size numEq() { return equations.size(); }

    void addEquation(equation* eq);
    void removeEquation(equation* eq);
    void removeAllEquations();

    _size iterations;
    float tolerance;
  protected:
    structs::list<physics::equation*> equations;
  };

}

#endif