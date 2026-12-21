// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_BODIES_BODY_H_
#define ENGINE_PHYSICS_BODIES_BODY_H_

#include "../../dll.h"
#include "../../math.h"
#include "../../platf.h"

#include "../material/material.h"
#include "../utils/events.h"

#include "../aabb.h"
#include "../shapes/box.h"
#include "../shapes/shape.h"

#include "../../data/objects.h"

namespace physics {

class world;

class body
  : public event_target
  , public data::component
{
public:
  static sp<physics::body>& superheavy();

  enum body_type
  {
    GHOST = 0,
    DYNAMIC = 1,
    STATIC = 2,
    KINEMATIC = 4
  };
  enum sleep_state
  {
    ZZZ_AWAKE = 0,
    ZZZ_SLEEPY = 1,
    ZZZ_SLEEPING = 2
  };

  static ENGINE_DATA _size idCounter;
  static ENGINE_DATA structs::string COLLIDE_EVENT_NAME;

  body(const body_type& typ = body::GHOST,
       const math::vec3& pos = cVEC_ZERO,
       const math::quat& rot = math::quat(),
       const float amass = 0.0f,
       shape* shape = NULL);
  ~body();

  // transforms
  math::vec3 pointToLocalFrame(const math::vec3& worldPoint);
  math::vec3 vectorToLocalFrame(const math::vec3& worldVector);
  math::vec3 pointToWorldFrame(const math::vec3& localPoint);
  math::vec3 vectorToWorldFrame(const math::vec3& localVector);
  // shapes
  body* addShape(shape* shape,
                 const math::vec3* _offset = NULL,
                 const math::quat* _orientation = NULL);
  void updateBoundingRadius();
  void updateAABB();

  // sleep methods
  void wakeUp();
  void sleep();
  void sleepTick(const float globaltime);

  void integrate(const float dt,
                 const bool quatNormalize,
                 const bool quatNormalizeFast);

  math::vec3 getVelocityAtWorldPoint(const math::vec3& wr);
  void updateSolveMassProperties();
  void updateInertiaWorld(const bool force = false);
  void updateMassProperties();

  _size id;

  world* world;
  material* material;

  body_type type;

  math::vec3 position, previousPosition, interpolatedPosition, initPosition;
  math::vec3 velocity, angularVelocity, initVelocity, initAngularVelocity;
  math::vec3 vlambda, wlambda;

  math::quat quaternion, initQuaternion, previousQuaternion,
    interpolatedQuaternion;

  math::vec3 force, torque;
  // mass
  float mass, invMass, invMassSolve;
  // inertia
  math::vec3 inertia, invInertia, invInertiaSolve;
  math::mat3 invInertiaWorld, invInertiaWorldSolve;
  // bounding
  aabb aabb;
  bool aabbNeedsUpdate;
  float boundingRadius;
  // collision filtering
  int32 collisionFilterGroup;
  int32 collisionFilterMask;
  bool collisionResponse;
  // damping
  float linearDamping, angularDamping;
  // limiting
  math::vec3 linearFactor, angularFactor;
  bool fixedRotation;
  // sleeping
  bool allowSleep;
  int sleepState;
  float sleepSpeedLimit;
  float sleepTimeLimit;
  float timeLastSleepy;
  bool _wakeUpAfterNarrowphase;
  _size worldIndex;

  // It and its object (ctx) move together, see data/objects/object_physics.h;
  // the place of the object when they last did. Off: whoever made the body moves
  // the object.
  bool follows_object = false;
  math::vec3 object_position;
  math::quat object_rotation;

  // shapes
  structs::list<shape*> shapes;
  structs::list<math::vec3> shapeOffsets;
  structs::list<math::quat> shapeOrientations;
};

}

#endif