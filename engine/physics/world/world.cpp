// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "../constraints/rigidconstraint.h"

#include "./world.h"

#include "../solvers/splitsolver.h"

//var ArrayCollisionMatrix = require('../collision/ArrayCollisionMatrix');
//var OverlapKeeper = require('../collision/OverlapKeeper');
//var aabb = require('../collision/aabb');

namespace physics {

world::world()
  : event_target()
  , last_dt(-1.0f)
  , allowSleep(true)
  , quatNormalizeSkip(0)
  , quatNormalizeFast(false)
  , time(0.0f)
  , accumulator(0.0f)
  , stepnumber(0)
  , default_dt(1.0f / 60.0f)
  , nextId(0)
  , gravity(math::vec3(0.0f, 0.0f, -9.8f))
  , solver(new split_solver(new gs_solver()))
  , narrowphase(new physics::narrowphase(this))
  , defaultMaterial(material("default"))
  , defaultContactMaterial(
      contact_material(&defaultMaterial, &defaultMaterial, 0.25f, 0.0f))
{
  defaultContactMaterial.contactEquationStiffness = 1e7f;
  defaultContactMaterial.contactEquationRelaxation = 4.0f;
  defaultContactMaterial.frictionEquationStiffness = 1e7f;
  defaultContactMaterial.frictionEquationRelaxation = 4.0f;
  defaultContactMaterial.friction = 0.3f;
  solver->iterations = 5;
  if (narrowphase != NULL) {
    narrowphase->enableFrictionReduction = true;
  }
}

world::~world()
{
  mSAFE_DELETE(solver);
  mSAFE_DELETE(narrowphase);
  reset();
}

void
world::reset()
{
  for (_size i = 0; i < constraints.size(); ++i) {
    delete constraints[i];
  }
  constraints.clear();
  bodies.clear();
  time = 0.0f;
  stepnumber = 0;
  last_dt = 0.0;
}

void
world::addConstraint(rigid_constraint* constraint)
{
  if (constraint == NULL) {
    return;
  }
  if (constraints.find(constraint) != constraints.end()) {
    return;
  }
  constraint->world = this;
  constraints.push_back(constraint);
}

void
world::removeConstraint(rigid_constraint* constraint)
{
  if (constraint == NULL) {
    return;
  }
  auto idx = constraints.find(constraint);
  if (idx != constraints.end()) {
    constraints.remove(idx);
    constraint->world = NULL;
  }
}

static event _addBodyEvent("addBody");
static event _removeBodyEvent("removeBody");

contact_material*
world::getContactMaterial(material* m1, material* m2)
{
  if (m1 == NULL || m2 == NULL) {
    return NULL;
  }
  return contactMaterialTable.get(m1->id, m2->id);
}

void
world::addBody(physics::body* body)
{
  if (bodies.find(body) != bodies.end()) {
    return;
  }
  //body->index = this.bodies.length;

  bodies.push_back(body);
  body->worldIndex = bodies.size() - 1;
  body->world = this;
  body->initPosition = body->position;
  body->initVelocity = body->velocity;
  body->timeLastSleepy = time;

  if (true) //(body instanceof body){
  {
    body->initAngularVelocity = body->angularVelocity;
    body->initQuaternion = body->quaternion;
  }

  /*this.collisionMatrix.setNumObjects(this.bodies.length);
    this.addBodyEvent.body = body;
    this.idToBodyMap[body.id] = body;
    this.dispatchEvent(this.addBodyEvent);
  }*/
}

void
world::removeBody(physics::body* body)
{
  //maybe don't call this function often
  body->world = NULL;
  _size n = bodies.size() - 1;
  auto idx = bodies.find(body);
  if (idx != bodies.end()) {
    bodies.remove(idx);
    for (_size i = 0; i < bodies.size(); ++i) {
      bodies[i]->worldIndex = i;
    }

    /*
    this.collisionMatrix.setNumObjects(n);
    this.removeBodyEvent.body = body;
    delete this.idToBodyMap[body.id];
    this.dispatchEvent(this.removeBodyEvent);
    */
  }
}

void
world::addMaterial(const material& m)
{
  materials.push_back(m);
}

void
world::addContactMaterial(const contact_material& cmat)
{
  //Add contact material
  contact_material* cmat_ = contactmaterials.push_back(cmat);

  //Add current contact material to the material table
  contactMaterialTable.set(cmat_->materials[0]->id, cmat_->materials[1]->id, cmat_);
}

} // namespace physics

#include "./world_step_impl.h"

/*
world.prototype.addConstraint = function(c){
    this.constraints.push(c);
};

world.prototype.removeConstraint = function(c){
    var idx = this.constraints.indexOf(c);
    if(idx!==-1){
        this.constraints.splice(idx,1);
    }
};
*/

/*
  world.prototype.getBodyById = function(id){
      return this.idToBodyMap[id];
  };
*/

/*
// TODO Make a faster map
world.prototype.getShapeById = function(id){
    var bodies = this.bodies;
    for(var i=0, bl = bodies.length; i<bl; i++){
        var shapes = bodies[i].shapes;
        for (var j = 0, sl = shapes.length; j < sl; j++) {
            var shape = shapes[j];
            if(shape.id === id){
                return shape;
            }
        }
    }
};
*/
