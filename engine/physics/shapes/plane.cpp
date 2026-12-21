// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./plane.h"

namespace physics {

  plane::plane():
      shape(shape::shape_type::plane)
    , worldNormalNeedsUpdate(true)
  {
    boundingSphereRadius= cFLOAT_LARGEST;
  }

  void plane::calculateLocalInertia(float mass, math::vec3& target) { target= cVEC_ZERO; }
  void plane::updateBoundingSphereRadius() { boundingSphereRadius= cFLOAT_LARGEST; }
  float plane::volume() { return cFLOAT_LARGEST; }
  void plane::computeWorldNormal(const math::quat& quat)
  {
    math::vec3 n= worldNormal;
    n= math::vec3(0.0f, 0.0f, 1.0f);
    n= quat*n;
    worldNormalNeedsUpdate = false;
  }

  //TODO: double check
  void plane::calculateWorldAABB(
      const math::vec3& apos, const math::quat& aquat
    , math::vec3& min, math::vec3& max
  )
  {
    math::vec3 tempNormal= math::vec3(0.0f, 0.0f, 1.0f);
    tempNormal= aquat*tempNormal;

    float maxVal = cFLOAT_LARGEST;
    min= math::vec3(-maxVal, -maxVal, -maxVal);
    max= math::vec3(maxVal, maxVal, maxVal);

    if(math::fabsf(tempNormal.x - 1.0f) < cEPS_E5){ max.x= apos.x; }
    if(math::fabsf(tempNormal.y - 1.0f) < cEPS_E5){ max.y= apos.y; }
    if(math::fabsf(tempNormal.z - 1.0f) < cEPS_E5){ max.z= apos.z; }

    if(math::fabsf(tempNormal.x + 1.0f) < cEPS_E5){ min.x= apos.x; }
    if(math::fabsf(tempNormal.y + 1.0f) < cEPS_E5){ min.y= apos.y; }
    if(math::fabsf(tempNormal.z + 1.0f) < cEPS_E5){ min.z= apos.z; }
  }

}