
#include "../platf.h"
#include "./simulation.h"
//#include "./cubes.h"

#include "./clock.h"
#include "./world/world.h"

namespace physics {

  void init_physics()
  {
    ASSERT(settings.stepFrequency % 60 == 0);//stepFrequency must be a multiple of 60.

    //var bodies = this.bodies = [];

    //Materials
    //math::vec4 materialColor= math::vec4(0xdd, 0xdd, 0xdd, 1.0f);
  }

  //SET SPOOK PARAMETERS!!!!
  //TODO: Find out when to call this
  void setGlobalSpookParams(world& world, const float k, const float d, const float h)
  {
    //Set for all constraints
    //TODO: Add constraint classes. No constraints yet.
    /*for(_size i= 0; i< world.constraints.size() ; i++)
    {
      physics::Constraint* c = world.constraints[i];
      for(_size j= 0; j< c->equations.size(); j++)
      {
        physics::equation* eq = c->equations[j];
        eq->setSpookParams(k, d, h);
      }
    }*/

    //Set for all contact materals
    for(_size i= 0; i< world.contactmaterials.size(); i++)
    {
      physics::contact_material& cm= world.contactmaterials[i];
      cm.contactEquationStiffness= k;
      cm.frictionEquationStiffness= k;
      cm.contactEquationRelaxation= d;
      cm.frictionEquationRelaxation= d;
    }

    world.defaultContactMaterial.contactEquationStiffness= k;
    world.defaultContactMaterial.frictionEquationStiffness= k;
    world.defaultContactMaterial.contactEquationRelaxation= d;
    world.defaultContactMaterial.frictionEquationRelaxation= d;
  }

  static float t= 0.0, newTime= 0.0, delta= 0.0, lastCallTime= 0.0;
  static bool resetCallTime= false;//TODO: maybe move this trigger to the settings

  void update(world& world, const float dt)
  {
    if (settings.paused) {
      return;
    }
    float h = dt;
    if (h > 1.0f / 20.0f) {
      h = 1.0f / 20.0f;
    }
    if (h > 1e-5f) {
      world.step(h);
    }
  }

  void pre_collisions(world& world)
  {
    world.allow_cont = false;
  }

  void begin() {
    physics::narrowphase::initColliderFuncs();
  }

  void end(world& world)
  {
    world.reset();
  }

  void add_body(world& world, physics::body* body)
  {
    world.addBody(body);
  }

}