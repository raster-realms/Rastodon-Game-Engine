// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_WORLD_WORLD_H_
#define ENGINE_PHYSICS_WORLD_WORLD_H_

#include "../../math.h"
#include "../../platf.h"

#include "../shapes/shape.h"
#include "../solvers/gssolver.h"
#include "../equations/equation.h"
#include "../equations/contactequation.h"
#include "../equations/frictionequation.h"
#include "./narrowphase.h"
#include "../utils/events.h"
#include "../utils/tupledictionary.h"
#include "../material/material.h"
#include "../material/contactmaterial.h"
#include "../objects/body.h"
#include "./broadphase_grid.h"

namespace physics {

  class rigid_constraint;

  struct world_step_stats
  {
    _size bodiesTotal = 0;
    _size bodiesDynamic = 0;
    _size bodiesAsleep = 0;
    _size jointsTotal = 0;
    _size jointsAsleep = 0;
    _size bodyPairsTested = 0;
    _size bodyPairsFiltered = 0;
    _size bodyPairsWithContacts = 0;
    _size contactEquations = 0;
    _size frictionEquations = 0;
    _size frictionTorsional = 0;
    _size jointEquations = 0;
    _size solverEquations = 0;
    _size solverIterations = 0;
    _size solverIterationLimit = 0;
    _size solverIslands = 0;
  };

  //Physics world class
  class world: public event_target
  {
  public:
    world();
    ~world();

    void reset();

    void step(const float dt, const float tpassed= 0.0f, const _size maxSubSteps= 10);
    void internalStep(const float dt);
    void generateContacts();

    contact_material* getContactMaterial(material* m1, material* m2);

    //constraints
    void addConstraint(rigid_constraint* constraint);
    void removeConstraint(rigid_constraint* constraint);

    //bodies
    void addBody(physics::body* body);
    void removeBody(physics::body* body);

    //materials
    void addMaterial(const material& m);
    void addContactMaterial(const contact_material& cmat);

    //bodies
    structs::list<body*> bodies;
    //structs::hashmap<structs::string, body*> idToBodyMap;

    //constraints
    structs::list<rigid_constraint*> constraints;
    //equations
    structs::list<contact_equation> contacts;
    structs::list<friction_equation> frictionEquations;

    solver* solver;
    narrowphase* narrowphase;
    broadphase_grid broadphaseGrid;

    bool allow_cont=false;

    //materials
    structs::list<material> materials;
    structs::list<contact_material> contactmaterials;
    tuple_dictionary<contact_material*> contactMaterialTable;
    //defaults
    material defaultMaterial;// = new material("default");
    contact_material defaultContactMaterial;// = new contact_material(this.defaultMaterial, this.defaultMaterial, { friction: 0.3, restitution: 0.0 });

    float last_dt;
    float accumulator;
    bool allowSleep;
    /*
      How often to normalize quaternions.
      Set to 0 for every step, 1 for every second etc..
      A larger value increases performance. If bodies tend to explode,
      set to a smaller value (zero to be sure nothing can go wrong).
      */
    _size quatNormalizeSkip;
    bool quatNormalizeFast;
    float time;
    _size stepnumber;
    float default_dt;
    _size nextId;
    math::vec3 gravity;
    world_step_stats stepStats;
  };

}

#endif