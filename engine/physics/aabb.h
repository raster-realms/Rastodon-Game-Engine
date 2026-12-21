// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_BODIES_AABB_H_
#define ENGINE_PHYSICS_BODIES_AABB_H_

#include "../math.h"

namespace physics {

  class aabb
  {
  public:
    inline aabb(const math::vec3& alower= cVEC_ZERO, const math::vec3& aupper= cVEC_ZERO):
        lowerBound(alower)
      , upperBound(aupper)
    {
      
    }

    inline aabb(const aabb& oth):
        lowerBound(oth.lowerBound)
      , upperBound(oth.upperBound)
    {}

    inline aabb* setFromPoints(
        math::vec3* points, _size npoints, math::vec3* position= NULL
      , math::quat* quaternion= NULL, float* skinSize= NULL
    )
    {
      math::vec3 &l= lowerBound, &u= upperBound;
      math::quat* q= quaternion;

      // Set to the first point
      l= points[0];
      if(q != NULL) { l= (*q)*l; }
      u= l;

      for(_size i= 1; i< npoints; i++)
      {
        math::vec3 p= points[i];

        if(q!= NULL) { p= (*q)*p; }

        if(p.x> u.x){ u.x= p.x; }
        if(p.x< l.x){ l.x= p.x; }
        if(p.y> u.y){ u.y= p.y; }
        if(p.y< l.y){ l.y= p.y; }
        if(p.z> u.z){ u.z= p.z; }
        if(p.z< l.z){ l.z= p.z; }
      }

      //Add offset
      if (position != NULL)
      {
        l= (*position)+l;
        u= (*position)+u;
      }

      if(skinSize != NULL)
      {
        l.x-= *skinSize; l.y-= *skinSize; l.z-= *skinSize;
        u.x+= *skinSize; u.y+= *skinSize; u.z+= *skinSize;
      }

      return this;
    }

    inline float volume() {
      math::vec3& l= lowerBound, u= upperBound;
      return (u.x - l.x) * (u.y - l.y) * (u.z - l.z);
    }

    //Extend this aabb so that it covers the given aabb too.
    inline void extend(const aabb& aabb)
    {
      lowerBound.x= math::fmin(lowerBound.x, aabb.lowerBound.x);
      upperBound.x= math::fmax(upperBound.x, aabb.upperBound.x);
      lowerBound.y= math::fmin(lowerBound.y, aabb.lowerBound.y);
      upperBound.y= math::fmax(upperBound.y, aabb.upperBound.y);
      lowerBound.z= math::fmin(lowerBound.z, aabb.lowerBound.z);
      upperBound.z= math::fmax(upperBound.z, aabb.upperBound.z);
    }

    inline bool overlaps(const aabb& aabb) const
    {
      return lowerBound.x <= aabb.upperBound.x &&
             upperBound.x >= aabb.lowerBound.x &&
             lowerBound.y <= aabb.upperBound.y &&
             upperBound.y >= aabb.lowerBound.y &&
             lowerBound.z <= aabb.upperBound.z &&
             upperBound.z >= aabb.lowerBound.z;
    }

    math::vec3 lowerBound, upperBound;
  };

}

/*
//Returns true if the given aabb overlaps this aabb.
aabb.prototype.overlaps = function(aabb){
    var l1 = this.lowerBound,
        u1 = this.upperBound,
        l2 = aabb.lowerBound,
        u2 = aabb.upperBound;

    //      l2        u2
    //      |---------|
    // |--------|
    // l1       u1

    var overlapsX = ((l2.x <= u1.x && u1.x <= u2.x) || (l1.x <= u2.x && u2.x <= u1.x));
    var overlapsY = ((l2.y <= u1.y && u1.y <= u2.y) || (l1.y <= u2.y && u2.y <= u1.y));
    var overlapsZ = ((l2.z <= u1.z && u1.z <= u2.z) || (l1.z <= u2.z && u2.z <= u1.z));

    return overlapsX && overlapsY && overlapsZ;
};

//Returns true if the given aabb is fully contained in this aabb.
aabb.prototype.contains = function(aabb){
    var l1 = this.lowerBound,
        u1 = this.upperBound,
        l2 = aabb.lowerBound,
        u2 = aabb.upperBound;

    //      l2        u2
    //      |---------|shapeAABB
    // |---------------|
    // l1              u1

    return (
        (l1.x <= l2.x && u1.x >= u2.x) &&
        (l1.y <= l2.y && u1.y >= u2.y) &&
        (l1.z <= l2.z && u1.z >= u2.z)
    );
};

aabb.prototype.getCorners = function(a, b, c, d, e, f, g, h){
    var l = this.lowerBound,
        u = this.upperBound;

    a.copy(l);
    b.set( u.x, l.y, l.z );
    c.set( u.x, u.y, l.z );
    d.set( l.x, u.y, u.z );
    e.set( u.x, l.y, l.z );
    f.set( l.x, u.y, l.z );
    g.set( l.x, l.y, u.z );
    h.copy(u);
};


var transformIntoFrame_corners = [
    new Vec3(),
    new Vec3(),
    new Vec3(),
    new Vec3(),
    new Vec3(),
    new Vec3(),
    new Vec3(),
    new Vec3()
];

//Get the representation of an aabb in another frame.
aabb.prototype.toLocalFrame = function(frame, target){

    var corners = transformIntoFrame_corners;
    var a = corners[0];
    var b = corners[1];
    var c = corners[2];
    var d = corners[3];
    var e = corners[4];
    var f = corners[5];
    var g = corners[6];
    var h = corners[7];

    // Get corners in current frame
    this.getCorners(a, b, c, d, e, f, g, h);

    // transform them to new local frame
    for(var i=0; i !== 8; i++){
        var corner = corners[i];
        frame.pointToLocal(corner, corner);
    }

    return target.setFromPoints(corners);
};

//Get the representation of an aabb in another frame.
aabb.prototype.toWorldFrame = function(frame, target){

    var corners = transformIntoFrame_corners;
    var a = corners[0];
    var b = corners[1];
    var c = corners[2];
    var d = corners[3];
    var e = corners[4];
    var f = corners[5];
    var g = corners[6];
    var h = corners[7];

    // Get corners in current frame
    this.getCorners(a, b, c, d, e, f, g, h);

    // transform them to new local frame
    for(var i=0; i !== 8; i++){
        var corner = corners[i];
        frame.pointToWorld(corner, corner);
    }

    return target.setFromPoints(corners);
};

//Check if the aabb is hit by a ray.
aabb.prototype.overlapsRay = function(ray){
    var t = 0;

    // ray.direction is unit direction vector of ray
    var dirFracX = 1 / ray._direction.x;
    var dirFracY = 1 / ray._direction.y;
    var dirFracZ = 1 / ray._direction.z;

    // this.lowerBound is the corner of aabb with minimal coordinates - left bottom, rt is maximal corner
    var t1 = (this.lowerBound.x - ray.from.x) * dirFracX;
    var t2 = (this.upperBound.x - ray.from.x) * dirFracX;
    var t3 = (this.lowerBound.y - ray.from.y) * dirFracY;
    var t4 = (this.upperBound.y - ray.from.y) * dirFracY;
    var t5 = (this.lowerBound.z - ray.from.z) * dirFracZ;
    var t6 = (this.upperBound.z - ray.from.z) * dirFracZ;

    // var tmin = Math.max(Math.max(Math.min(t1, t2), Math.min(t3, t4)));
    // var tmax = Math.min(Math.min(Math.max(t1, t2), Math.max(t3, t4)));
    var tmin = Math.max(Math.max(Math.min(t1, t2), Math.min(t3, t4)), Math.min(t5, t6));
    var tmax = Math.min(Math.min(Math.max(t1, t2), Math.max(t3, t4)), Math.max(t5, t6));

    // if tmax < 0, ray (line) is intersecting aabb, but whole aabb is behing us
    if (tmax < 0){
        //t = tmax;
        return false;
    }

    // if tmin > tmax, ray doesn't intersect aabb
    if (tmin > tmax){
        //t = tmax;
        return false;
    }

    return true;
}
*/

#endif