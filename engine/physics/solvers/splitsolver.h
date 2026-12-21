// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_SOLVERS_SPLITSOLVER_H_
#define ENGINE_PHYSICS_SOLVERS_SPLITSOLVER_H_

#include "../../math.h"
#include "../../platf.h"

#include "../equations/equation.h"
#include "../world/world.h"

#include "./solver.h"

namespace physics {

  //TODO: double check this class and improve performance, where possible!

  //Splits the equations into islands and solves them independently. Can improve performance.
  class split_solver: public solver
  {
  public:
    class node_
    {
    public:
      node_(body* abod= NULL): body(abod), visited(false) {}
      body* body;
      structs::list<split_solver::node_*> children;
      structs::list<equation*> eqs;
      bool visited;
    };

    split_solver(solver* asubsolv);
    ~split_solver();
    virtual _size solve(const float dt, physics::world* world);

    inline split_solver::node_ createNode() { return split_solver::node_(); }
    void bfs(split_solver::node_* root,
             structs::list<body*>& bds,
             structs::binheap<equation*>& eqs);

    solver* subsolver;
    structs::list<node_> nodes;
    structs::list<body*> islandBodies_;
    //node_ nodePool[128];

    split_solver::node_* getUnvisitedNode(structs::list<split_solver::node_*>& nodes_,
                                       const bool skipStatic = true);
    split_solver::node_* getUnvisitedNode(structs::list<split_solver::node_>& nodes_,
                                         const bool skipStatic = true);
  };

}

#endif