#include "./arbiter.h"
#include "../../boxes/aabb.h"
#include "../../plane.h"
#include "../../sphere.h"
#include "../../prim/triangle.h"

namespace geom {
  namespace collisions {

  bool arbiter::intersects(const geom::aabb& boxA, const geom::aabb& boxB, geom::contact* contact)
  {
    const math::vec3& amin= boxA.vmin();
    const math::vec3& amax= boxA.vmax();
    const math::vec3& bmin= boxB.vmin();
    const math::vec3& bmax= boxB.vmax();
    if(
        amin.x < bmax.x &&
        amax.x > bmin.x &&
        amin.y < bmax.y &&
        amax.y > bmin.y &&
        amin.z < bmax.z &&
        amax.z > bmin.z
    )
    {
      if(contact != NULL)//add contact point
      {
        geom::contact& cont_= *contact;
        cont_.wra= boxA.closest_point(boxB.center());//- boxA.center();
        cont_.wrb= boxB.closest_point(boxA.center());//- boxB.center();
        math::vec3 dr= cont_.wrb-cont_.wra;
        cont_.dra = -dr;
        cont_.drb = dr;
      }
      return true;
    }
    return false;
  }

  bool arbiter::intersects(const geom::aabb& aabb, const geom::sphere& sph, geom::contact* contact)
  {
    const math::vec3 aabbC= aabb.closest_point(sph.basis.pos());
    math::vec3 sdist = sph.basis.pos() - aabbC;
    if(aabb.is_inside(sph.basis.pos()) || sdist.length2() < sph.radius * sph.radius)
    {
      if(contact != NULL)
      {
        geom::contact& cont_= *contact;
        float slen= sdist.length();
        float len= sph.radius- slen;
        ASSERT(slen > cEPS_E4);
        const math::vec3 distN= sdist/slen;

        cont_.wra= aabbC- aabb.center();
        cont_.wrb= (-distN)*sph.radius+ sph.basis.pos();

        cont_.dra = distN*len;
        cont_.drb = -distN*len;
      }
      return true;
    }
    return false;
  }

  bool arbiter::intersects(const geom::sphere& sphA, const geom::sphere& sphB, geom::contact* contact)
  {
    const math::vec3 dc= sphB.basis.pos() - sphA.basis.pos();
    float d = dc.length2();
    float r = (sphA.radius + sphB.radius);
    if(d < r*r)
    {
      if(contact != NULL)
      {
        geom::contact& cont_= *contact;
        float dclen= dc.length();
        float penetr = r - dclen;
        ASSERT(dclen > cEPS_E4);
        math::vec3 n_ = dc / dclen;

        cont_.wra= n_*sphA.radius + sphA.basis.pos();
        cont_.wrb= -n_*sphB.radius + sphB.basis.pos();

        cont_.dra = n_ * penetr;
        cont_.drb = -n_ * penetr;
      }
      return true;
    }
    return false;
  }

  bool arbiter::intersects(const geom::aabb& aabb, const geom::plane& plane, geom::contact* contact)
  {
    const math::vec3& aabbCenter= aabb.center();
    const math::vec3& extents= aabb.half_length();

    float r=
      extents.x*math::fabs(plane.normal().x)
      + extents.y*math::fabs(plane.normal().y)
      + extents.z*math::fabs(plane.normal().z)
    ;

    float s_ = plane.normal().dot(aabbCenter - plane.basis.pos());
    if(math::fabs(s_) <= r)
    {
      if(contact != NULL)
      {
        geom::contact& cont_= *contact;
        math::vec3 n_= plane.normal();
        //cont_.nb= plane.normal;
        cont_.wra= aabb.closest_point(aabbCenter+(-n_*extents));//somewhat fishy, TODO: fix it!!!
        cont_.wrb= (-n_*s_+aabbCenter);

        const math::vec3 dr= cont_.wrb- cont_.wra;//actually points toward a
        cont_.dra = dr;
        cont_.drb = -dr;
      }
      return true;
    }
    return false;
  }

  bool arbiter::intersects(const geom::aabb& aabb, const geom::triangle& trgl, geom::contact* contact)
  {
    const math::vec3& aabbCenter= aabb.center();
    const math::vec3& extents= aabb.half_length();

    const math::vec3& va_= trgl.a,
      vb_= trgl.b,
      vc_= trgl.c;

    //translate triangle as conceptually moving aabb to origin
    math::vec3 v0 = va_ - aabbCenter,
      v1 = vb_ - aabbCenter,
      v2 = vc_ - aabbCenter;

    //compute edge vectors for triangle
    math::vec3 f0 = v1 - v0,
      f1 = v2 - v1,
      f2 = v0 - v2;

    //test axes a00..a22 (category 3)
    math::vec3 a00 = math::vec3( 0, -f0.z, f0.y ),
      a01 = math::vec3( 0, -f1.z, f1.y ),
      a02 = math::vec3( 0, -f2.z, f2.y ),
      a10 = math::vec3( f0.z, 0, -f0.x ),
      a11 = math::vec3( f1.z, 0, -f1.x ),
      a12 = math::vec3( f2.z, 0, -f2.x ),
      a20 = math::vec3( -f0.y, f0.x, 0 ),
      a21 = math::vec3( -f1.y, f1.x, 0 ),
      a22 = math::vec3( -f2.y, f2.x, 0 );

    //test axis a00
    float p0 = v0.dot(a00),
      p1 = v1.dot(a00),
      p2 = v2.dot(a00),
      r = extents.y*math::fabs(f0.z) + extents.z*math::fabs(f0.y);

    //axis is a separating axis
    if(math::fmax(-math::fmax(p0, p1, p2), math::fmin(p0, p1, p2))> r) return false;

    //test axis a01
    p0 = v0.dot(a01);
    p1 = v1.dot(a01);
    p2 = v2.dot(a01);
    r = extents.y*math::fabs(f1.z) + extents.z*math::fabs(f1.y);

    //axis is a separating axis
    if(math::fmax(-math::fmax(p0, p1, p2), math::fmin(p0, p1, p2))> r) return false;

    //test axis a02
    p0 = v0.dot(a02);
    p1 = v1.dot(a02);
    p2 = v2.dot(a02);
    r = extents.y*math::fabs(f2.z) + extents.z*math::fabs(f2.y);

    //axis is a separating axis
    if(math::fmax(-math::fmax(p0, p1, p2), math::fmin(p0, p1, p2))> r) return false;

    // Test axis a10
    p0 = v0.dot(a10);
    p1 = v1.dot(a10);
    p2 = v2.dot(a10);
    r = extents.x*math::fabs(f0.z) + extents.z*math::fabs(f0.x);
    
    //axis is a separating axis
    if(math::fmax(-math::fmax(p0, p1, p2), math::fmin(p0, p1, p2))> r) return false;

    // Test axis a11
    p0 = v0.dot(a11);
    p1 = v1.dot(a11);
    p2 = v2.dot(a11);
    r = extents.x*math::fabs(f1.z) + extents.z*math::fabs(f1.x);

    //axis is a separating axis
    if(math::fmax(-math::fmax(p0, p1, p2), math::fmin(p0, p1, p2))> r) return false;

    // Test axis a12
    p0 = v0.dot(a12);
    p1 = v1.dot(a12);
    p2 = v2.dot(a12);
    r = extents.x*math::fabs(f2.z) + extents.z*math::fabs(f2.x);

    //axis is a separating axis
    if(math::fmax(-math::fmax(p0, p1, p2), math::fmin(p0, p1, p2))> r) return false;

    // Test axis a20
    p0 = v0.dot( a20 );
    p1 = v1.dot( a20 );
    p2 = v2.dot( a20 );
    r = extents.x*math::fabs(f0.y) + extents.y*math::fabs(f0.x);

    //axis is a separating axis
    if(math::fmax(-math::fmax(p0, p1, p2), math::fmin(p0, p1, p2))> r) return false;

    //test axis a21
    p0 = v0.dot(a21);
    p1 = v1.dot(a21);
    p2 = v2.dot(a21);
    r = extents.x*math::fabs(f1.y) + extents.y*math::fabs(f1.x);

    //axis is a separating axis
    if(math::fmax(-math::fmax(p0, p1, p2), math::fmin(p0, p1, p2))> r) return false;

    // Test axis a22
    p0 = v0.dot(a22);
    p1 = v1.dot(a22);
    p2 = v2.dot(a22);
    r = extents.x*math::fabs(f2.y) + extents.y*math::fabs(f2.x);

    //axis is a separating axis
    if(math::fmax(-math::fmax(p0, p1, p2), math::fmin(p0, p1, p2))> r) return false;

    if(math::fmax(v0.x, v1.x, v2.x)< -extents.x || math::fmin(v0.x, v1.x, v2.x)> extents.x) return false;
    if(math::fmax(v0.y, v1.y, v2.y)< -extents.y || math::fmin(v0.y, v1.y, v2.y)> extents.y) return false;
    if(math::fmax(v0.z, v1.z, v2.z)< -extents.z || math::fmin(v0.z, v1.z, v2.z)> extents.z) return false;

    geom::plane plane((f1.cross(f0)).normal());
    //plane.m_normal = ;
    plane.basis.set_pos(plane.normal().dot(va_));

    return arbiter::intersects(aabb, plane, contact);
  }


  bool arbiter::intersects(const geom::sphere& sph, const geom::triangle& trgl, geom::contact* contact)
  {
    //vs plane of triangle face
    const math::vec3& va_= trgl.a,
      vb_= trgl.b,
      vc_= trgl.c;

    const math::vec3 sphCenter= sph.basis.pos();

    math::vec3 A= va_- sphCenter;
    math::vec3 B= vb_- sphCenter;
    math::vec3 C= vc_- sphCenter;
    float rr = sph.radius * sph.radius;
    math::vec3 V= (B-A).cross(C-A);
    float d = A.dot(V);
    float e = V.dot(V);

    if ( d * d > rr * e ) return false;

    //vs triangle vertex
    float aa = A.dot( A ), ab = A.dot(B), ac = A.dot(C),
    bb = B.dot(B), bc = B.dot(C), cc = C.dot(C);

    if(
      ((aa > rr) && (ab > aa) && (ac > aa)) ||
      ((bb > rr) && (ab > bb) && (bc > bb)) ||
      ((cc > rr) && (ac > cc) && (bc > cc))
    ) return false;

    //vs edge
    math::vec3 AB= B-A,
    BC= C-B,
    CA= A-C;
    float d1 = ab - aa,
    d2 = bc - bb,
    d3 = ac - cc,
    e1 = AB.dot(AB),
    e2 = BC.dot(BC),
    e3 = CA.dot(CA);

    math::vec3 Q1= A*e1- AB*d1,
    Q2= B*e2- BC*d2,
    Q3= C*e3- CA*d3,
    QC= C*e1-Q1,
    QA= A*e2-Q2,
    QB= B*e3-Q3;

    if(
      (Q1.dot(Q1) > rr*e1*e1) && (Q1.dot(QC) >= 0) ||
      (Q2.dot(Q2) > rr*e2*e2) && (Q2.dot(QA) >= 0) ||
      (Q3.dot(Q3) > rr*e3*e3) && (Q3.dot(QB) >= 0)
    ) return false;


    float distance = math::sqrtf(d*d/e) - sph.radius;

    if(contact != NULL)
    {
      geom::contact& cont_= *contact;
      const math::vec3 nnorm= trgl.normal();
      cont_.wra= nnorm*distance + sph.basis.pos();
      cont_.wrb= cont_.wra;// - trgl.center();
      
      const math::vec3 dr= cont_.wrb- cont_.wra;
      cont_.dra = dr;
      cont_.drb = -dr;
    }
    return true;
  }

  //frustrum
  bool arbiter::intersects(const geom::frustrum& frustrum, const geom::aabb& aabb)
  {
    //const math::vec3& min= aabb.vmin(), max= aabb.vmax();

    for(int pi = 0; pi < 6; pi++)
    {
      math::vec3 n =  frustrum.planes_[pi].xyz();
      float d = -frustrum.planes_[pi].w;

      if(
          n.dot(aabb[0]) < d && n.dot(aabb[1]) < d && n.dot(aabb[2]) < d && n.dot(aabb[3]) < d
        && n.dot(aabb[4]) < d && n.dot(aabb[5]) < d && n.dot(aabb[6]) < d && n.dot(aabb[7]) < d
      )
      { return false; }
    }

    return true;
  }

  bool arbiter::intersects(const geom::frustrum& frustrum, const geom::sphere& sph)
  {
    for(int pi= 0; pi< 6; pi++)
    {
      if (frustrum.planes_[pi].xyz().dot(sph.basis.pos()) + frustrum.planes_[pi].w < -sph.radius) {
        return false;
      }
    }
    return true;
  }

  }
}