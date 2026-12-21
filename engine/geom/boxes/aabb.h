#ifndef ENGINE_GEOM_AABB_H_
#define ENGINE_GEOM_AABB_H_

#include "../../math.h"
#include "../ray.h"
#include "./abox.h"

namespace geom {

  class aabb_tree_node;
  class collider;
  class convex_tree_node;

  //AXIS-ALIGNED BOUNDING BOX
  class aabb:
    public aBOX
  {
  public:
    aabb();
    aabb(const math::vec3& vMin, const math::vec3& vMax);
    aabb(const aabb& orig);

    virtual ~aabb();

    virtual const math::vec3 vmin() const;
    virtual const math::vec3 vmax() const;

    virtual void expand(const math::vec3& v);
    virtual void translate(const math::vec3& offset);
    virtual void scale(const math::vec3& scale);

    virtual const math::vec3 operator [] (uint32 index) const;
    geom::aabb operator + (const geom::aabb& aabb) const;
    geom::aabb operator + (const math::vec3& v) const;
    geom::aabb operator - (const geom::aabb& aabb) const;
    geom::aabb operator * (const math::mat4& m) const;
    geom::aabb operator * (const math::mat3& m) const;
    geom::aabb operator * (const math::quat& q) const;
    const geom::aabb intersection2D(const geom::aabb& oth) const;
  
    geom::convex_tree_node* treeNode;//optional tree node pointer
    geom::collider* collider;

    virtual bool is_inside(const math::vec3& point) const;
    const math::vec3 closest_point(const math::vec3& p) const;
    bool intersects(const geom::aabb& oth) const;

    void reorder();

    //rays
    bool intersects(const geom::ray& ray, float& outLength, math::vec3& outNormal) const;
  
  protected:
    math::vec3 m_vmin, m_vmax;
  };

}
#endif
