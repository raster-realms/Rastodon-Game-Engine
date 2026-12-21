#include "../math.h"
#include "./cylinder.h"

namespace geom {

  cylinder::cylinder(
      const math::basis& basis, const float zbase
    , const float zcap, const float radius
  ):
      geom::convex_collider(basis), radius(radius)
    , z_base(zbase), z_cap(zcap)
  {}

  cylinder::cylinder(const geom::cylinder& oth):
      geom::convex_collider(oth.basis), radius(oth.radius)
    , z_base(oth.z_base), z_cap(oth.z_cap)
  {}

  cylinder::~cylinder() {}

  //collider
  math::vec3 cylinder::support(const math::vec3& dir) const
  {
    math::vec3 invdir = basis.invrot()*dir;//find support in model space

    math::vec3 dir_xy= math::vec3(invdir.x, invdir.y, 0);
    math::vec3 result= basis.scale()*invdir.normal()*radius;
    result.z = (invdir.z>0) ? z_cap : z_base;

    //return result;
    return basis.rot()*result + basis.pos();//convert support to world space
  }

  geom::aabb cylinder::aabound()
  {
    geom::aabb _aabb= geom::aabb(math::vec3(-radius, -radius, z_base), math::vec3(radius, radius, z_cap));
    //_aabb.scale(math::vec3(radius, radius, (z_cap-z_base)*0.5f));
    _aabb= _aabb*basis.scale();
    _aabb= _aabb*basis.rot();
    _aabb.translate(basis.pos());
    _aabb.collider= this;
    return _aabb;
  }

  math::vec3 cylinder::surf_normal(const math::vec3& locat)
  {
    ASSERT(false);
    return cGLOBAL_VEC_UP;
  }

}