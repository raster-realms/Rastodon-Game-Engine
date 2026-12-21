// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./body.h"
#include "../world/world.h"

#include "../shapes/box.h"

namespace physics {

_size body::idCounter = 0;
structs::string body::COLLIDE_EVENT_NAME = "collide";

sp<physics::body>&
body::superheavy()
{
  static sp<physics::body> superheavy_;
  if (&superheavy_ == NULL) {
    superheavy_ = sp<physics::body>(new physics::body(physics::body::STATIC));
  }
  return superheavy_;
}

body::body(const body_type& typ,
           const math::vec3& pos,
           const math::quat& orient,
           const float amass,
           shape* shape)
  : event_target()
  , data::component((uint32)data::component_type::COMP_PHYS_BODY)
  , id(body::idCounter++)
  , type(typ)
  , world(NULL)
  , material(NULL)
  // collision filtering
  , collisionFilterGroup(1)
  , collisionFilterMask(-1)
  , collisionResponse(true)
  // pos
  , position(pos)
  , previousPosition(pos)
  , interpolatedPosition(pos)
  , initPosition(pos)
  // orientation
  , quaternion(orient)
  , initQuaternion(orient)
  , previousQuaternion(orient)
  , interpolatedQuaternion(orient)
  // mass
  , mass(amass)
  , invMass(amass > 0.0f ? 1.0f / mass : 0.0f)
  , invMassSolve(0.0f)
  // damping
  , linearDamping(0.01)
  , angularDamping(0.01)
  // sleeping
  , allowSleep(true)
  , sleepState(0)
  , sleepSpeedLimit(0.05f)
  , sleepTimeLimit(0.4f)
  , timeLastSleepy(0.0f)
  , _wakeUpAfterNarrowphase(false)
  , worldIndex(cNPOS)
  // limiting
  , linearFactor(cVEC_ONE)
  , angularFactor(cVEC_ONE)
  , fixedRotation(false)
  // bounding
  , aabb(NULL)
  , aabbNeedsUpdate(true)
  , boundingRadius(0.0f)
{
  if (shape != NULL) {
    addShape(shape);
  }

  ASSERT((mass > 0.0f && type != body::STATIC) || type == body::STATIC ||
         type == body::KINEMATIC);
  updateMassProperties();
}

body::~body()
{
  if (world != NULL) {
    world->removeBody(this);
  }
  for (int i_ = 0; i_ < shapes.size(); i_++)
    mSAFE_DELETE(shapes[i_]);
  shapes.clear();
}

static event _wakeupEvent("wakeup");
static event _sleepyEvent("sleepy");
static event _sleepEvent("sleep");

// sleep methods
void
body::wakeUp()
{
  int s = sleepState;
  sleepState = body::ZZZ_AWAKE;
  _wakeUpAfterNarrowphase = false;
  if (s == body::ZZZ_SLEEPING) {
    dispatchEvent(&_wakeupEvent);
  }
}

void
body::sleep()
{
  sleepState = body::ZZZ_SLEEPING;
  velocity = cVEC_ZERO;
  angularVelocity = cVEC_ZERO;
  _wakeUpAfterNarrowphase = false;
}

void
body::sleepTick(const float globaltime)
{
  if (!allowSleep)
    return;

  // int sleepState = sleepState;
  float speedSquared = velocity.length2() + angularVelocity.length2();
  float speedLimitSquared =
    math::powf(sleepSpeedLimit, 2); // TODO: don't calc this on every tick

  if (sleepState == body::ZZZ_AWAKE && speedSquared < speedLimitSquared) {
    sleepState = body::ZZZ_SLEEPY; // sleepy
    timeLastSleepy = globaltime;
    dispatchEvent(&_sleepyEvent);
  } else if (sleepState == body::ZZZ_SLEEPY &&
             speedSquared > speedLimitSquared) {
    wakeUp(); // wake up
  } else if (sleepState == body::ZZZ_SLEEPY &&
             (globaltime - timeLastSleepy) > sleepTimeLimit) {
    sleep(); // sleeping
    dispatchEvent(&_sleepEvent);
  }
}

// Get world velocity of a point in the body.
math::vec3
body::getVelocityAtWorldPoint(const math::vec3& wr)
{
  math::vec3 r_, res_;
  r_ = wr - position;
  res_ = angularVelocity.cross(r_);
  res_ += velocity;
  return res_;
}

// If the body is sleeping, it should be immovable / have infinite mass during
// solve. We solve it by having a separate "solve mass".
void
body::updateSolveMassProperties()
{
  if (sleepState == body::ZZZ_SLEEPING || type == body::KINEMATIC ||
      type == body::STATIC) {
    invMassSolve = 0.0f;
    invInertiaSolve = cVEC_ZERO;
    invInertiaWorldSolve.set_zero();
  } else {
    invMassSolve = invMass;
    invInertiaSolve = invInertia;
    invInertiaWorldSolve = invInertiaWorld;
  }
}

math::vec3
body::pointToLocalFrame(const math::vec3& worldPoint)
{
  math::vec3 res_ = worldPoint - position;
  res_ = quaternion.conjugate() * res_;
  return res_;
}

math::vec3
body::vectorToLocalFrame(const math::vec3& worldVector)
{
  // var result = result || new Vec3();
  math::vec3 res_ = quaternion.conjugate() * worldVector;
  return res_;
}

math::vec3
body::pointToWorldFrame(const math::vec3& localPoint)
{
  math::vec3 res_ = quaternion * localPoint;
  res_ = res_ + position;
  return res_;
}

math::vec3
body::vectorToWorldFrame(const math::vec3& localVector)
{
  math::vec3 res_ = quaternion * localVector;
  return res_;
}

body*
body::addShape(shape* shape,
               const math::vec3* _offset,
               const math::quat* _orientation)
{
  shapes.push_back(shape);

  math::vec3 offset = cVEC_ZERO;
  math::quat orientation;
  if (_offset != NULL) {
    offset.x = _offset->x;
    offset.y = _offset->y;
    offset.z = _offset->z;
  }
  if (_orientation != NULL) {
    orientation.x = _orientation->x;
    orientation.y = _orientation->y;
    orientation.z = _orientation->z;
    orientation.w = _orientation->w;
  }
  shapeOffsets.push_back(offset);
  shapeOrientations.push_back(orientation);

  shape->collisionFilterGroup = collisionFilterGroup;
  shape->collisionFilterMask = collisionFilterMask;

  updateMassProperties();
  updateBoundingRadius();

  aabbNeedsUpdate = true;
  shape->body = this;

  return this;
}

void
body::updateBoundingRadius()
{
  float radius = 0;
  for (_size i = 0; i < shapes.size(); i++) {
    shape* shape = shapes[i];
    shape->updateBoundingSphereRadius();
    float offset = shapeOffsets[i].length();
    float r = shape->boundingSphereRadius;
    if (offset + r > radius) {
      radius = offset + r;
    }
  }

  boundingRadius = radius;
}

void
body::updateAABB()
{
  _size N = shapes.size();
  math::vec3 offset = cVEC_ZERO;
  math::quat orientation;
  math::quat& bodyQuat = quaternion;

  physics::aabb shapeAABB;

  for (_size i = 0; i < N; i++) {
    shape* shape = shapes[i];
    // Get shape world position
    offset = bodyQuat * shapeOffsets[i];
    offset = offset + position;

    // Get shape world quaternion
    orientation = shapeOrientations[i] * bodyQuat;

    // Get shape aabb
    shape->calculateWorldAABB(
      offset, orientation, shapeAABB.lowerBound, shapeAABB.upperBound);

    if (i == 0) {
      this->aabb = shapeAABB;
    } else {
      this->aabb.extend(shapeAABB);
    }
  }

  aabbNeedsUpdate = false;
}

// TODO: Double check this
void
body::updateInertiaWorld(const bool force)
{
  math::vec3 I = invInertia;
  if (I.x == I.y && I.z == I.y && !force) {
    return;
  }
  math::mat3 rot;
  rot.set_rot(quaternion);
  invInertiaWorld = rot * math::mat3(I) * rot.transpose();
}

void
body::updateMassProperties()
{
  invMass = (mass > 0.0) ? 1.0 / mass : 0.0;
  math::vec3 I = inertia;
  bool fixed = fixedRotation;

  if (shapes.size() == 1) {
    shapes[0]->calculateLocalInertia(mass, I);
  } else {
    updateAABB();
    math::vec3 halfExtents =
      math::vec3((aabb.upperBound.x - aabb.lowerBound.x) / 2.0,
                 (aabb.upperBound.y - aabb.lowerBound.y) / 2.0,
                 (aabb.upperBound.z - aabb.lowerBound.z) / 2.0);
    box::calculateInertia(halfExtents, mass, I);
  }

  invInertia = math::vec3(I.x > 0.0 && !fixed ? 1.0 / I.x : 0.0,
                          I.y > 0.0 && !fixed ? 1.0 / I.y : 0.0,
                          I.z > 0.0 && !fixed ? 1.0 / I.z : 0.0);
  updateInertiaWorld(true);
}

void
quat_integrate(math::quat& target,
               const math::vec3& angularVelocity,
               const float dt,
               const math::vec3& angularFactor)
{
  // return;
  // target= math::quat();
  // target = target || new Quaternion();

  float ax = angularVelocity.x * angularFactor.x,
        ay = angularVelocity.y * angularFactor.y,
        az = angularVelocity.z * angularFactor.z, bx = target.x, by = target.y,
        bz = target.z, bw = target.w;

  float half_dt = dt * 0.5;

  target.x += half_dt * (ax * bw + ay * bz - az * by);
  target.y += half_dt * (ay * bw + az * bx - ax * bz);
  target.z += half_dt * (az * bw + ax * by - ay * bx);
  target.w += half_dt * (-ax * bx - ay * by - az * bz);
}

/**
 * Approximation of quaternion normalization. Works best when quat is already
 * almost-normalized.
 * @method normalizeFast
 * @see http://jsperf.com/fast-quaternion-normalization
 * @author unphased, https://github.com/unphased
 */
void
quat_normalize_fast(math::quat& target)
{
  float f = (3.0 - (target.x * target.x + target.y * target.y +
                    target.z * target.z + target.w * target.w)) /
            2.0;
  if (math::fabsf(f) < cEPS_E5) {
    target.x = 0.0;
    target.y = 0.0;
    target.z = 0.0;
    target.w = 0.0;
  } else {
    target.x *= f;
    target.y *= f;
    target.z *= f;
    target.w *= f;
  }
}

void
body::integrate(const float dt,
                const bool quatNormalize,
                const bool quatNormalizeFast)
{
  // Save previous position
  previousPosition = position;
  previousQuaternion = quaternion;

  // integration is done only for dynamic and kinematic bodies
  if (!(type == body::DYNAMIC || type == body::KINEMATIC) ||
      sleepState == body::ZZZ_SLEEPING) {
    return;
  }

  math::vec3 &velo = velocity, &angularVelo = angularVelocity;
  math::vec3& pos = position;
  math::vec3 &force_ = force, &torque_ = torque;
  math::quat& quat_ = quaternion;
  float invMass_ = invMass;
  math::mat3& invInertia_ = invInertiaWorld;
  math::vec3& linearFactor_ = linearFactor;

  float iMdt = invMass_ * dt;
  velo.x += force_.x * iMdt * linearFactor_.x;
  velo.y += force_.y * iMdt * linearFactor_.y;
  velo.z += force_.z * iMdt * linearFactor_.z;

  math::vec3& angularFactor_ = angularFactor;
  math::vec3 tau(torque_.x * angularFactor_.x,
                 torque_.y * angularFactor_.y,
                 torque_.z * angularFactor_.z);
  angularVelo += (invInertia_ * tau) * dt;

  // Use new velocity  - leap frog
  pos.x += velo.x * dt;
  pos.y += velo.y * dt;
  pos.z += velo.z * dt;

  quat_integrate(quat_, angularVelo, dt, angularFactor_);

  if (quatNormalize) {
    quat_.normalize();
    // if(quatNormalizeFast) { quat_normalize_fast(quat_); }
    // else { quat_.normalize(); }
  }
  aabbNeedsUpdate = true;

  // Update world inertia
  updateInertiaWorld();
}

}

/*
var Body_applyForce_r = new Vec3();
var Body_applyForce_rotForce = new Vec3();
body.prototype.applyForce = function(force,relativePoint){
    if(this.type !== body.DYNAMIC){ // Needed?
        return;
    }

    // Compute produced rotational force
    var rotForce = Body_applyForce_rotForce;
    relativePoint.cross(force,rotForce);

    // Add linear force
    this.force.vadd(force,this.force);

    // Add rotational force
    this.torque.vadd(rotForce,this.torque);
};

var Body_applyLocalForce_worldForce = new Vec3();
var Body_applyLocalForce_relativePointWorld = new Vec3();
body.prototype.applyLocalForce = function(localForce, localPoint){
    if(this.type !== body.DYNAMIC){
        return;
    }

    var worldForce = Body_applyLocalForce_worldForce;
    var relativePointWorld = Body_applyLocalForce_relativePointWorld;

    // transform the force vector to world space
    this.vectorToWorldFrame(localForce, worldForce);
    this.vectorToWorldFrame(localPoint, relativePointWorld);

    this.applyForce(worldForce, relativePointWorld);
};

var Body_applyImpulse_r = new Vec3();
var Body_applyImpulse_velo = new Vec3();
var Body_applyImpulse_rotVelo = new Vec3();
body.prototype.applyImpulse = function(impulse, relativePoint){
    if(this.type !== body.DYNAMIC){
        return;
    }

    // Compute point position relative to the body center
    var r = relativePoint;

    // Compute produced central impulse velocity
    var velo = Body_applyImpulse_velo;
    velo.copy(impulse);
    velo.mult(this.invMass,velo);

    // Add linear impulse
    this.velocity.vadd(velo, this.velocity);

    // Compute produced rotational impulse velocity
    var rotVelo = Body_applyImpulse_rotVelo;
    r.cross(impulse,rotVelo);

    /
    rotVelo.x *= this.invInertia.x;
    rotVelo.y *= this.invInertia.y;
    rotVelo.z *= this.invInertia.z;
    /
    this.invInertiaWorld.vmult(rotVelo,rotVelo);

    // Add rotational Impulse
    this.angularVelocity.vadd(rotVelo, this.angularVelocity);
};

var Body_applyLocalImpulse_worldImpulse = new Vec3();
var Body_applyLocalImpulse_relativePoint = new Vec3();
body.prototype.applyLocalImpulse = function(localImpulse, localPoint){
    if(this.type !== body.DYNAMIC){
        return;
    }

    var worldImpulse = Body_applyLocalImpulse_worldImpulse;
    var relativePointWorld = Body_applyLocalImpulse_relativePoint;

    // transform the force vector to world space
    this.vectorToWorldFrame(localImpulse, worldImpulse);
    this.vectorToWorldFrame(localPoint, relativePointWorld);

    this.applyImpulse(worldImpulse, relativePointWorld);
};

var Body_updateMassProperties_halfExtents = new Vec3();
*/