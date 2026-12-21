#ifndef ENGINE_GEOM_SPHERE_H_
#define ENGINE_GEOM_SPHERE_H_

#include "../math.h"
#include "./ray.h"

#include "./collisions/colliders/collider.h"

//#include <ode/ode.h>

#include "../physics/simulation.h"
namespace geom{

  class sphere:
    public geom::convex_collider
  {
  public:
    void post_create();

    sphere(const math::vec3& center, const float radius= 1.0f);
    sphere(const math::basis& basis, const float radius= 1.0f);
    sphere(const geom::sphere& oth);
    virtual ~sphere();

    float radius;    

    //collider
    virtual math::vec3 support(const math::vec3& dir) const;
    virtual geom::aabb aabound();

    //sphere
    virtual math::vec3 surf_normal(const math::vec3& point);
    virtual math::vec3 clossest_point(const math::vec3& p);

    //rays
    virtual bool raycast(const geom::ray& ray, const geom::collider* self, geom::raycast_res& res);    

    mCLONEABLE(geom::sphere);

  private:

    //rays
    float find_sphere_intersection_length(const geom::ray& ray) const;
  };

}
#endif
