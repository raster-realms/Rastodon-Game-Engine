// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./sphere.h"

namespace physics {

sphere::sphere(float radius)
  : shape(shape::shape_type::sphere)
  , radius(radius)
{
  updateBoundingSphereRadius();
}

sphere::~sphere() {}

void
sphere::updateBoundingSphereRadius()
{
  boundingSphereRadius = radius;
}

void
sphere::calculateLocalInertia(float mass, math::vec3& target)
{
  const float i = 0.4f * mass * radius * radius;
  target.x = i;
  target.y = i;
  target.z = i;
}

float
sphere::volume()
{
  return (4.0f / 3.0f) * cPI * radius * radius * radius;
}

void
sphere::calculateWorldAABB(const math::vec3& apos,
                           const math::quat& aquat,
                           math::vec3& min,
                           math::vec3& max)
{
  (void)aquat;
  min = math::vec3(apos.x - radius, apos.y - radius, apos.z - radius);
  max = math::vec3(apos.x + radius, apos.y + radius, apos.z + radius);
}

}
