#include "./convexpolytope.h"

namespace geom {

  convex_polytope::convex_polytope(
      const math::vec3* pnts
    , const _size numPoints
  ):
      geom::convex_collider()
    , points(structs::list<math::vec3>(pnts, numPoints))
  {}
  convex_polytope::convex_polytope(const geom::convex_polytope& oth):
      geom::convex_collider(oth)
    , points(oth.points)
    //, num_points(oth.num_points)
  {}
  
  convex_polytope::~convex_polytope() {}

  //collider
  math::vec3 convex_polytope::support(const math::vec3& dir) const
  {
    math::vec3 invdir = basis.invrot()*dir;

    math::vec3 furthest_point = points[0];
    float max_dot = furthest_point.dot(invdir);

    for(int i=1; i< points.size(); i++)
    {
      math::vec3 v = points[i];
      float d = v.dot(invdir);
      if(d > max_dot){
        max_dot = d;
        furthest_point = v;
      }
    }
    return basis*furthest_point;
  }

  geom::aabb convex_polytope::aabound()
  {
    //TODO: Optimize! This can be made on init.
    math::vec3 minVert= math::vec3(0.0f), maxVert= math::vec3(0.0f);
    for(int dim= 0; dim< 3; dim++)
    {
      float maxDim=-cNINF, minDim=cINF;
      for(int vi= 0; vi< points.size(); vi++)
      {
        math::vec3 vert_ = points[vi];

        if(vert_[dim] > maxDim) maxDim= vert_[dim];
        if(vert_[dim] < minDim) minDim= vert_[dim];
      }
      minVert[dim]= minDim;
      maxVert[dim]= maxDim;
    }

    geom::aabb _aabb= geom::aabb(basis.scale()*minVert, basis.scale()*maxVert);
    _aabb= _aabb*basis.rot();
    _aabb.translate(basis.pos());
    _aabb.collider= this;
    return _aabb;
  }

}