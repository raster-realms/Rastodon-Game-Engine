// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./solver.h"
#include "../world/world.h"

namespace physics {

solver::solver(const _size aitt, const float atoler)
  : iterations(aitt)
  , tolerance(atoler)
{
}

_size
solver::solve(const float dt, physics::world* world)
{
  return 0.0f;
} // Should return the number of iterations done!

// Add an equation
void
solver::addEquation(equation* eq)
{
  if (eq->enabled)
    equations.push_back(eq);
}

// Remove an equation
void
solver::removeEquation(equation* eq)
{
  equations.remove(equations.find(eq));
}

// Add all equations
void
solver::removeAllEquations()
{
  equations.clear();
}

}